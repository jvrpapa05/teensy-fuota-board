// Copyright (c) 2026 PHITES, https://innotech.ph. SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// The messages are in docs/protocol/README.md of tracegale-firmware.
#include "FuotaTracegale.h"
#include "fuota_flash.h"
#include <Entropy.h>
#include <stdarg.h>

extern "C" {
#include "tinycrypt/ecc.h"
#include "tinycrypt/ecc_dh.h"
#include "tracegale/der.h"
#include "tracegale/identity.h"
#include "tracegale/sha256.h"
}

LOG_MODULE_REGISTER(fuota);

// tinycrypt asks for its random numbers here: from the chip's hardware generator.
extern "C" int default_CSPRNG(uint8_t *out, unsigned int len) {
  while (len--) *out++ = Entropy.random();
  return 1;
}

static const uint32_t STATE_MAGIC = 0x31544746;  // "FGT1"
static const uint32_t UPDATE = FUOTA_SLOT1 + FUOTA_SECTOR;
static const uint32_t MCUBOOT = 0x60000000;
static const uint32_t CHECKPOINT = 0x10000;      // what a power cut can cost
static const uint32_t TRIAL_MS = 15 * 60 * 1000;
static const uint32_t REPLY_MS = 30000;
// Some networks never deliver a reply as large as a 4 KB piece: on one, only its first 2 KB
// arrived. Then the pieces asked for are this large, until the board restarts.
static const uint32_t SMALL_PIECE = 999;
static const uint32_t DATA_OVERHEAD = 25;        // the most IMG_DATA adds

enum { IDLE, DOWNLOADING, INSTALLING, RESULT };
enum {  // short names for the outcomes in wire.h
  INSTALLED = TG_WIRE_OUTCOME_INSTALLED,
  NOT_STARTED = TG_WIRE_OUTCOME_NOT_STARTED,
  REVERTED = TG_WIRE_OUTCOME_REVERTED,
  DAMAGED = TG_WIRE_OUTCOME_DAMAGED,
  TOO_LARGE = TG_WIRE_OUTCOME_TOO_LARGE,
  NOT_AN_IMAGE = TG_WIRE_OUTCOME_NOT_AN_IMAGE,
  DOWNGRADE = TG_WIRE_OUTCOME_DOWNGRADE,
  STORAGE = TG_WIRE_OUTCOME_STORAGE,
  UNSUPPORTED_KIND = TG_WIRE_OUTCOME_UNSUPPORTED_KIND,
};

static const char *explain(s76_result r) {
  switch (r) {
    case S76_OK: return "";
    case S76_ERR_NO_REPLY: return "the modem does not answer";
    case S76_ERR_AT: return "the modem refused a command";
    case S76_ERR_NOT_REGISTERED: return "no mobile network";
    case S76_ERR_CERT: return "the modem did not take the certificates";
    case S76_ERR_DNS: return "server name not found";
    case S76_ERR_TLS: return "no secure connection to the server";
    case S76_ERR_REFUSED: return "the server refused this device";
    case S76_ERR_CONNECT: return "cannot connect to the server";
    case S76_ERR_SEND: return "sending failed";
    case S76_ERR_TIMEOUT: return "the server does not answer";
    case S76_ERR_CONN_LOST: return "connection lost";
    case S76_ERR_TOO_LARGE: return "the server's answer is too long";
    default: return "the server's answer makes no sense";
  }
}

static const char *explain_outcome(uint8_t outcome) {
  switch (outcome) {
    case INSTALLED: return "the update is installed";
    case NOT_STARTED: return "the update was not installed";
    case REVERTED: return "the new version did not work, so the old one is back";
    case DAMAGED: return "the download was damaged";
    case TOO_LARGE: return "the update is too large";
    case NOT_AN_IMAGE: return "the update is not an .update.bin file";
    case DOWNGRADE: return "the update is older than this version";
    case STORAGE: return "the update could not be written to flash";
    default: return "this kind of update is not supported";
  }
}

static void sha256(uint32_t addr, uint32_t len, uint8_t out[32]) {
  tg_sha256 ctx;
  tg_sha256_init(&ctx);
  tg_sha256_update(&ctx, (const uint8_t *)addr, len);
  tg_sha256_final(&ctx, out);
}

// The hash of all but the code: of the header, and of what follows the code. It is the same before
// and after MCUboot has decrypted the code, and no two updates have the same.
static bool image_id(uint32_t image, uint32_t size, uint8_t out[32]) {
  const uint8_t *data = (const uint8_t *)image;
  uint32_t code_size, header_size = data[8] | data[9] << 8;
  memcpy(&code_size, data + 12, 4);
  if (size < 32 || header_size < 32 || header_size >= size || code_size >= size - header_size) return false;
  tg_sha256 ctx;
  tg_sha256_init(&ctx);
  tg_sha256_update(&ctx, data, 32);
  tg_sha256_update(&ctx, data + header_size + code_size, size - header_size - code_size);
  tg_sha256_final(&ctx, out);
  return true;
}

// Looks for the only place in MCUboot with these bytes. Returns its address, or 0.
static uint32_t in_mcuboot(const uint8_t *bytes, uint32_t length, uint32_t room) {
  for (uint32_t at = MCUBOOT; at < FUOTA_SLOT0 - length - room; at++) {
    if (!memcmp((const void *)at, bytes, length)) return at;
  }
  return 0;
}

// After the code: a head of 4 bytes, and then entries of type, length and data. Returns the data of
// the one with this type and length, or NULL.
static const uint8_t *image_entry(uint32_t image, uint32_t size, uint32_t type, uint32_t length) {
  const uint8_t *data = (const uint8_t *)image;
  uint32_t code_size;
  memcpy(&code_size, data + 12, 4);
  uint64_t at = (uint64_t)(data[8] | data[9] << 8) + code_size + 4;
  while (at + 4 <= size) {
    uint32_t entry_type = data[at] | data[at + 1] << 8, entry_length = data[at + 2] | data[at + 3] << 8;
    if (at + 4 + entry_length > size) return nullptr;
    if (entry_type == type) return entry_length == length ? data + at + 4 : nullptr;
    at += 4 + entry_length;
  }
  return nullptr;
}

// Is the update signed with the key that Upload put into MCUboot? MCUboot refuses any other,
// but cannot say so. True also if that cannot be told.
static bool signed_for_this_board(uint32_t image, uint32_t size) {
  static const uint8_t key_start[] = {  // how a P-256 public key begins
    0x30, 0x59, 0x30, 0x13, 0x06, 0x07, 0x2A, 0x86, 0x48, 0xCE, 0x3D, 0x02, 0x01, 0x06,
    0x08, 0x2A, 0x86, 0x48, 0xCE, 0x3D, 0x03, 0x01, 0x07, 0x03, 0x42, 0x00, 0x04};
  const uint32_t KEY_SIZE = 91;
  uint32_t key = in_mcuboot(key_start, sizeof(key_start), KEY_SIZE);
  const uint8_t *signer = image_entry(image, size, 0x01, 32);
  if (!key || !signer) return true;
  uint8_t hash[32];
  sha256(key, KEY_SIZE, hash);
  return !memcmp(signer, hash, sizeof(hash));
}

static void hmac(const uint8_t *key, uint32_t key_length, const uint8_t *a, uint32_t a_length, const uint8_t *b, uint32_t b_length,
                 uint8_t out[32]) {
  uint8_t pad[64] = {};
  memcpy(pad, key, key_length);  // never more than 32 here
  tg_sha256 ctx;
  for (uint8_t &p : pad) p ^= 0x36;
  tg_sha256_init(&ctx);
  tg_sha256_update(&ctx, pad, sizeof(pad));
  tg_sha256_update(&ctx, a, a_length);
  tg_sha256_update(&ctx, b, b_length);
  tg_sha256_final(&ctx, out);
  for (uint8_t &p : pad) p ^= 0x36 ^ 0x5C;
  tg_sha256_init(&ctx);
  tg_sha256_update(&ctx, pad, sizeof(pad));
  tg_sha256_update(&ctx, out, 32);
  tg_sha256_final(&ctx, out);
}

// Can MCUboot decrypt the update, with the key that Upload put into it? It does the same as
// MCUboot up to the point where that shows: at the seal on the update's own key.
static bool opens_on_this_board(uint32_t image, uint32_t size) {
  static const uint8_t key_start[] = {  // how MCUboot keeps a private key
    0x30, 0x13, 0x06, 0x07, 0x2A, 0x86, 0x48, 0xCE, 0x3D, 0x02, 0x01, 0x06, 0x08, 0x2A, 0x86, 0x48, 0xCE, 0x3D, 0x03,
    0x01, 0x07, 0x04, 0x6D, 0x30, 0x6B, 0x02, 0x01, 0x01, 0x04, 0x20};
  uint32_t flags;
  memcpy(&flags, (const uint8_t *)image + 16, 4);
  if (!(flags & 0x04)) return true;  // not encrypted
  uint32_t key = in_mcuboot(key_start, sizeof(key_start), 32);
  const uint8_t *entry = image_entry(image, size, 0x32, 65 + 32 + 16);  // a public key, the seal, and the locked key
  if (!key || !entry) return false;
  uint8_t secret[32], first[32], second[32], seal[32], seal_key[32];
  static const uint8_t none[32] = {}, info[] = "MCUBoot_ECIES_v1\x01";
  if (uECC_valid_public_key(entry + 1, uECC_secp256r1()) ||
      !uECC_shared_secret(entry + 1, (const uint8_t *)key + sizeof(key_start), secret, uECC_secp256r1())) return false;
  hmac(none, 32, secret, 32, nullptr, 0, secret);  // HKDF
  hmac(secret, 32, info, 17, nullptr, 0, first);
  uint8_t more[32 + 17];
  memcpy(more, first, 32);
  memcpy(more + 32, info, 16);
  more[48] = 2;
  hmac(secret, 32, more, sizeof(more), nullptr, 0, second);
  memcpy(seal_key, first + 16, 16);
  memcpy(seal_key + 16, second, 16);
  hmac(seal_key, 32, entry + 65 + 32, 16, nullptr, 0, seal);
  return !memcmp(seal, entry + 65, sizeof(seal));
}

// Version a is older than version b; both are in MCUboot's header format.
static bool older(const uint8_t *a, const uint8_t *b) {
  uint64_t x = (uint64_t)a[0] << 56 | (uint64_t)a[1] << 48 | (uint64_t)a[3] << 40 | (uint64_t)a[2] << 32;
  uint64_t y = (uint64_t)b[0] << 56 | (uint64_t)b[1] << 48 | (uint64_t)b[3] << 40 | (uint64_t)b[2] << 32;
  uint32_t i, j;
  memcpy(&i, a + 4, 4);
  memcpy(&j, b + 4, 4);
  return (x | i) < (y | j);
}

// --- stored state ---

// Two places for an identity, each of two sectors in turn. The first is the one that versions before 0.27.0 know. When an update
// moves the board to another server, its identity there goes into the other place. So the old version still finds its own if it
// comes back: that stays as it was.
static uint32_t state_at(int place, uint32_t count) { return FUOTA_STORAGE + (place * 2 + count % 2) * FUOTA_SECTOR; }
static const uint32_t HOME_MAGIC = 0x31484746;  // "FGH1"

static uint32_t crc32(const void *data, uint32_t len) {
  uint32_t crc = 0xFFFFFFFF;
  for (const uint8_t *p = (const uint8_t *)data; len--; p++) {
    crc ^= *p;
    for (int i = 0; i < 8; i++) crc = crc >> 1 ^ (crc & 1 ? 0xEDB88320 : 0);
  }
  return ~crc;
}

bool FuotaTracegale::save() {
  struct {
    State state;
    Home home;
  } both;
  state.count++;
  state.crc = crc32(&state, offsetof(State, crc));
  home.crc = crc32(&home, offsetof(Home, crc));
  both.state = state;
  both.home = home;
  uint32_t at = state_at(place, state.count);
  uint32_t size = home.magic == HOME_MAGIC ? sizeof(both) : sizeof(State);
  if (!fuota_erase(at)) return fail("flash erase failed");
  for (uint32_t done = 0; done < size; done += 256) {
    uint32_t n = size - done < 256 ? size - done : 256;
    if (!fuota_program(at + done, (const uint8_t *)&both + done, n)) return fail("flash write failed");
  }
  return true;
}

const FuotaTracegale::Home *FuotaTracegale::home_of(const State *s) {
  const Home *h = (const Home *)(s + 1);
  return h->magic == HOME_MAGIC && h->crc == crc32(h, offsetof(Home, crc)) ? h : nullptr;
}

const FuotaTracegale::State *FuotaTracegale::newest(int place) {
  const State *found = nullptr;
  for (int i = 0; i < 2; i++) {
    const State *s = (const State *)state_at(place, i);
    if (s->magic == STATE_MAGIC && s->cert_len <= sizeof(s->cert) && s->crc == crc32(s, offsetof(State, crc)) &&
        (!place || home_of(s)) && (!found || s->count >= found->count)) found = s;
  }
  return found;
}

// Another name for the same server makes another one. That does no harm: see join().
void FuotaTracegale::server_id(uint8_t out[32]) {
  uint32_t n = strlen(host) + 1;
  memcpy(buffer, host, n);
  memcpy(buffer + n, ca, ca_len);
  sha256((uint32_t)(uintptr_t)buffer, n + ca_len, out);
}

bool FuotaTracegale::start() {
  if (started) return true;
  Entropy.Initialize();  // first: check_in() needs random numbers also when this fails, and would wait for them for ever
  if (!FUOTA.available()) return fail("not started by MCUboot");
  char number[8];
  mqtt_port = value("CONFIG_TRACEGALE_SERVER_PORT_MQTT", number, sizeof(number)) ? atoi(number) : 8883;
  https_port = value("CONFIG_TRACEGALE_SERVER_PORT_HTTPS", number, sizeof(number)) ? atoi(number) : 8443;
  if (!value("CONFIG_TRACEGALE_SERVER_HOST", host, sizeof(host)) ||
      !(ca_len = decoded("CONFIG_TRACEGALE_SERVER_CA", ca, sizeof(ca))))
    return fail("the server is missing in TRACEGALE_CONF");
  // The place that has an identity for this server, or else the one of the last server that a version was confirmed on.
  uint8_t server[32];
  server_id(server);
  const State *found = nullptr;
  uint32_t most = 0, last = 0;
  bool is_here = false;
  for (int i = 0; i < 2; i++) {
    const State *s = newest(i);
    const Home *h = s ? home_of(s) : nullptr;
    if (h && h->moves > last) last = h->moves;
    bool matches = h && s->cert_len && !memcmp(h->server, server, sizeof(server));
    if (!s || (is_here && !matches) || (found && !matches && !(h && h->moves > most))) continue;
    found = s, place = i, is_here = matches;
    most = h ? h->moves : 0;
  }
  state = found ? *found : State();
  state.magic = STATE_MAGIC;
  home = found && home_of(found) ? *home_of(found) : Home();
  origin = is_here || !state.cert_len ? HERE : home.magic ? ELSEWHERE : UNKNOWN;
  if (last > most) state.phase = IDLE;  // back on a server after another one: the update that led away is no news
  message_id = Entropy.random();
  boot_number = Entropy.random();
  note_crash();
  started = true;
  return true;
}

// --- configuration: lines like NAME="value", as in the server's build file ---

uint32_t FuotaTracegale::value(const char *name, char *out, uint32_t size) {
  uint32_t n = strlen(name);
  for (const char *line = conf; line; line = strchr(line, '\n')) {
    while (*line == '\n' || *line == ' ') line++;
    if (strncmp(line, name, n) || line[n] != '=') continue;
    line += n + 1;
    if (*line == '"') line++;
    uint32_t len = strcspn(line, "\"\r\n");
    if (len >= size) return 0;
    memcpy(out, line, len);
    out[len] = 0;
    return len;
  }
  return 0;
}

// Base64, also the kind for URLs. Returns how many bytes, 0 if it is not valid.
static uint32_t decode64(const char *from, uint8_t *out, uint32_t size) {
  uint32_t bits = 0, have = 0, n = 0;
  for (; *from && *from != '='; from++) {
    char c = *from;
    int v = c >= 'A' && c <= 'Z' ? c - 'A' : c >= 'a' && c <= 'z' ? c - 'a' + 26 : c >= '0' && c <= '9' ? c - '0' + 52
          : c == '+' || c == '-' ? 62 : c == '/' || c == '_' ? 63 : -1;
    if (v < 0) return 0;
    bits = bits << 6 | v;
    have += 6;
    if (have >= 8) {
      have -= 8;
      if (n == size) return 0;
      out[n++] = bits >> have;
    }
  }
  return n;
}

uint32_t FuotaTracegale::decoded(const char *name, uint8_t *out, uint32_t size) {
  char *text = (char *)buffer;
  return value(name, text, sizeof(buffer)) ? decode64(text, out, size) : 0;
}

const char *FuotaTracegale::serial() {
  static char text[24];
  uint32_t n = HW_OCOTP_MAC0 & 0xFFFFFF;
  if (n < 10000000) n *= 10;  // as the PC shows it
  snprintf(text, sizeof(text), "teensy-%lu", (unsigned long)n);
  return text;
}

const char *FuotaTracegale::device_id() {
  static char text[TG_IDENTITY_MAX + 1];
  if (!start() || !state.cert_len || tg_identity_from_cert(state.cert, state.cert_len, text, sizeof(text))) return "";
  return text;
}

// --- modem ---

void FuotaTracegale::io_write(void *self, const uint8_t *data, size_t len) {
  ((FuotaTracegale *)self)->io->write(data, len);
}

int FuotaTracegale::io_read(void *self, uint32_t timeout) {
  FuotaTracegale *t = (FuotaTracegale *)self;
  uint32_t from = millis();
  while (!t->io->available()) {
    if (millis() - from >= timeout) return -1;
    if (t->while_waiting) t->while_waiting();
    yield();
  }
  return t->io->read();
}

uint32_t FuotaTracegale::io_now(void *) { return millis(); }

// Sends a command; true if OK came. All that came is in reply, as far as it fits.
bool FuotaTracegale::command(const char *text, char *reply, uint32_t size) {
  uint32_t n = 0, from = millis();
  while (io->available()) io->read();  // left from what the sketch did
  io->write((const uint8_t *)text, strlen(text));
  io->write((const uint8_t *)"\r", 1);
  reply[0] = 0;
  while (millis() - from < 1000) {
    int c = io_read(this, 100);
    if (c < 0) continue;
    if (n == size - 1) memmove(reply, reply + 1, --n);
    reply[n++] = c;
    reply[n] = 0;
    if (strstr(reply, "\nOK\r\n")) return true;
    if (strstr(reply, "\nERROR\r\n")) return false;
  }
  return false;
}

// The key as PKCS #8, with its public half.
bool FuotaTracegale::key_file(const uint8_t key[32], uint8_t out[KEY_FILE_SIZE]) {
  static const uint8_t head[] = {0x30, 0x81, 0x87, 0x02, 0x01, 0x00, 0x30, 0x13, 0x06, 0x07, 0x2a, 0x86, 0x48, 0xce,
                                 0x3d, 0x02, 0x01, 0x06, 0x08, 0x2a, 0x86, 0x48, 0xce, 0x3d, 0x03, 0x01, 0x07, 0x04,
                                 0x6d, 0x30, 0x6b, 0x02, 0x01, 0x01, 0x04, 0x20};
  static const uint8_t middle[] = {0xa1, 0x44, 0x03, 0x42, 0x00, 0x04};
  static_assert(sizeof(head) + 32 + sizeof(middle) + 64 == KEY_FILE_SIZE, "");
  memcpy(out, head, sizeof(head));
  memcpy(out += sizeof(head), key, 32);
  memcpy(out += 32, middle, sizeof(middle));
  return uECC_compute_public_key(key, out + sizeof(middle), uECC_secp256r1());
}

bool FuotaTracegale::open(const uint8_t *der, uint32_t der_len, const uint8_t key[32]) {
  uint8_t pkcs8[KEY_FILE_SIZE];
  char identity[TG_IDENTITY_MAX + 1];
  if (!key_file(key, pkcs8) || tg_identity_from_cert(der, der_len, identity, sizeof(identity)))
    return fail("the stored certificate or key is damaged");

  if (link) {
    s76_result r = S76_ERR_CONNECT;
    link->while_waiting = while_waiting;
    link->is_http = transport == TRACEGALE_HTTPS;
    for (int i = 0; i < 2; i++) {
      r = link->open(host, port(), identity, {ca, der, pkcs8, ca_len, der_len, sizeof(pkcs8)});
      if (r == S76_OK) break;
      link->close();
      if (r == S76_ERR_REFUSED || (!i && !reset_modem("no connection"))) break;
    }
    memset(pkcs8, 0, sizeof(pkcs8));
    last_result = r;
    return r == S76_OK || fail(explain(r));
  }

  s76_io calls = {};
  calls.ctx = this;
  calls.write = io_write;
  calls.read = io_read;
  calls.now_ms = io_now;
  s76_result r = S76_ERR_NO_REPLY;
  for (int i = 0; i < 2; i++) {
    s76_config c = {};
    c.host = host;
    c.port = port();
    c.http = transport == TRACEGALE_HTTPS;
    c.local_port = 20000 + Entropy.random(40000);
    c.identity = identity;
    c.ca = ca;
    c.ca_len = ca_len;
    c.cert = der;
    c.cert_len = der_len;
    c.key = pkcs8;
    c.key_len = sizeof(pkcs8);
    // Written only when needed: it wears the modem's flash. Another modem may have been fitted.
    c.stored = imei[0] && !strcmp(imei, filled_imei) && !strcmp(identity, filled_for);
    c.keepalive_s = 300;
    c.register_timeout_ms = 60000;
    s76_mqtt_init(&mqtt, &calls);
    r = s76_mqtt_open(&mqtt, &c);
    if (r == S76_OK) {
      strcpy(filled_imei, imei);
      strcpy(filled_for, identity);
      break;
    }
    if (r == S76_ERR_NO_REPLY || r == S76_ERR_NOT_REGISTERED) break;
    if (r == S76_ERR_TLS || r == S76_ERR_REFUSED || r == S76_ERR_CERT || i) filled_for[0] = 0;
    if (mqtt.detail != S76_DETAIL_STUCK) {
      s76_mqtt_close(&mqtt);
    } else if (!reset_modem("the modem hangs in a connection")) {
      memset(pkcs8, 0, sizeof(pkcs8));
      return fail("the modem hangs in a connection");
    }
    if (r == S76_ERR_REFUSED) break;
  }
  memset(pkcs8, 0, sizeof(pkcs8));
  last_result = r;
  return r == S76_OK || fail(explain(r));
}

// A SIM7600 keeps something of a connection that is closed while an answer is still due. If
// another one is open 202 s after the last request on it, the modem restarts by itself: 7 of
// 7 on the bench, firmware LE20B04SIM7600G. Restarting it now prevents that.
void FuotaTracegale::close() {
  if (link) link->close();
  else s76_mqtt_close(&mqtt);
  bool answer_due = last_result == S76_ERR_TIMEOUT || last_result == S76_ERR_SEND;
  if (answer_due && !mqtt.modem_restarted) reset_modem("an answer never came");
}

// The sketch's way, or else the modem's own, which takes some 30 seconds.
bool FuotaTracegale::reset_modem(const char *why) {
  void (*restart)() = restart_modem ? restart_modem : link ? link->port->restart : nullptr;
  if (link && !restart) return false;
  say("%s: restarting the modem", why);
  extend_trial();
  if (restart) {
    restart();
    return true;
  }
  char reply[64];
  if (!command("AT+CRESET", reply, sizeof(reply))) return false;
  uint32_t from = millis();
  while (millis() - from < 20000) io_read(this, 100);  // it still answers just before it goes down
  bool answers = false;
  for (int i = 0; i < 30 && !answers; i++) answers = command("AT", reply, sizeof(reply));
  if (answers && !echo) command("ATE0", reply, sizeof(reply));  // as the sketch had it
  return answers;
}

void FuotaTracegale::say(const char *format, ...) {
  if (!log) return;
  char line[128];
  va_list arguments;
  va_start(arguments, format);
  int length = vsnprintf(line, sizeof(line) - 2, format, arguments);
  va_end(arguments);
  if (length > (int)sizeof(line) - 3) length = sizeof(line) - 3;
  memcpy(line + length, "\r\n", 2);
  log->write((const uint8_t *)"Tracegale: ", 11);
  log->write((const uint8_t *)line, length + 2);
}

// --- messages ---

void FuotaTracegale::begin(tg_writer &w, uint32_t type, uint32_t fields) {
  tg_write_begin(&w, buffer, sizeof(buffer), type, ++message_id, fields);
}

// The answer is in buffer. False also if the server answered with an error.
bool FuotaTracegale::exchange(tg_writer &w, tg_message &reply) {
  size_t len = 0;
  s76_result r = link ? link->exchange(buffer, w.len, buffer, sizeof(buffer), &len, REPLY_MS)
                      : s76_mqtt_exchange(&mqtt, buffer, w.len, buffer, sizeof(buffer), &len, REPLY_MS);
  last_result = r;
  reply = tg_message();
  error_code = 0;
  if (r != S76_OK && mqtt.modem_restarted) {
    retry_after = 15;  // the modem needs a few seconds to start; then on at once
    return fail("the modem restarted by itself");
  }
  int status = link ? link->status : mqtt.http_status;
  if (r == S76_ERR_BAD_REPLY && status) {  // from a proxy, or a server that is no Tracegale
    static char text[48];
    snprintf(text, sizeof(text), "the server answered with HTTP %d", status);
    return fail(text);
  }
  if (r != S76_OK) return fail(explain(r));
  if (tg_read_message(buffer, len, &reply) || reply.id != message_id) return fail(explain(S76_ERR_BAD_REPLY));
  if (reply.type == TG_ACK) {
    uint32_t bits = 0;
    tg_read_uint(&reply, 0, &bits);
    if (bits & TG_PENDING_UPDATE) pending_update = true;  // the answers to logs do not repeat it
  }
  if (reply.type != TG_ERROR) return true;
  uint32_t code = 0;
  tg_read_uint(&reply, 0, &code);
  tg_read_uint(&reply, 1, &retry_after);
  error_code = code;
  if (code == TG_WIRE_ERR_PENDING_APPROVAL) return fail("waiting for approval in the web app");
  if (code == TG_WIRE_ERR_NOT_AUTHORIZED) return fail("the server refused this device");
  if (code == TG_WIRE_ERR_RATE_LIMITED || code == TG_WIRE_ERR_SERVER_BUSY) return fail("the server is busy");
  return fail("the server answered with an error");
}

bool FuotaTracegale::acknowledged(tg_writer &w) {
  tg_message reply;
  return exchange(w, reply) && (reply.type == TG_ACK || fail(explain(S76_ERR_BAD_REPLY)));
}

// Reads the enrollment key's certificate into cert, and its secret from the token.
uint32_t FuotaTracegale::enrollment(uint8_t key[33]) {
  char token[64];
  uint32_t cert_len = decoded("CONFIG_TRACEGALE_ENROLL_CERT", cert, sizeof(cert));
  if (cert_len && value("CONFIG_TRACEGALE_ENROLL_TOKEN", token, sizeof(token)) && !strncmp(token, "tge_", 4) &&
      decode64(token + 4, key, 33) == 32) return cert_len;
  fail("the token is missing in TRACEGALE_CONF");
  return 0;
}

// A new board, or one that an update has moved to another server. It joins that with the key that it has, which is why it may always
// ask: a server that knows the board already gives it the same certificate again, and one that does not takes it as a new board.
// Before asking, the key is stored for that server. Nothing is changed in the place of the old identity, where the old version looks.
bool FuotaTracegale::join() {
  const State before = state;
  const Home home_before = home;
  const int place_before = place;
  error_code = 0;
  Home asked = {};
  asked.magic = HOME_MAGIC;
  server_id(asked.server);
  if (before.cert_len) {
    say(origin == ELSEWHERE ? "another server than before: joining %s" : "not known as before: asking %s to join", host);
    place = 1 - place;
    const State *there = newest(place);
    bool is_stored = there && !there->cert_len && !memcmp(home_of(there)->server, asked.server, sizeof(asked.server)) &&
                     !memcmp(there->key, before.key, sizeof(before.key));
    uint32_t count = there ? there->count : 0;
    state = State();
    state.magic = STATE_MAGIC;
    state.count = count;
    memcpy(state.key, before.key, sizeof(state.key));
    state.have_key = 1;
    home = asked;
    if (!is_stored && !save()) return false;
  }
  home = asked;
  bool joined = enroll();
  if (!before.cert_len) return joined;
  if (joined && (state.cert_len != before.cert_len || memcmp(state.cert, before.cert, state.cert_len))) {
    origin = HERE;
    return true;
  }
  // Not now. Or it is the same server after all, perhaps with another name: then it goes on with what it had.
  state = before;
  home = home_before;
  place = place_before;
  if (joined) origin = HERE;
  return joined;
}

// The version is confirmed, so this is the server of this board from now on.
void FuotaTracegale::stay() {
  uint8_t server[32];
  server_id(server);
  const State *other = newest(1 - place);
  const Home *other_home = other ? home_of(other) : nullptr;
  uint32_t other_moves = other_home ? other_home->moves : 0;
  if (home.magic && !memcmp(home.server, server, sizeof(server)) && home.moves > other_moves) return;
  home.magic = HOME_MAGIC;
  memcpy(home.server, server, sizeof(server));
  home.moves = other_moves + 1;
  save();
}

// With the token of an enrollment key, the device gets a certificate for its own key.
bool FuotaTracegale::enroll() {
  uint8_t claim_key[33], point[65];
  uint32_t cert_len = enrollment(claim_key);
  has_token = cert_len;
  if (!cert_len) return false;
  if (!state.have_key) {
    if (!uECC_make_key(point + 1, state.key, uECC_secp256r1())) return fail("cannot make a key");
    state.have_key = 1;
    if (!save()) return false;
  }
  say("joining the server as %s", serial());
  point[0] = 4;
  if (!uECC_compute_public_key(state.key, point + 1, uECC_secp256r1())) return fail("the stored key is damaged");
  if (!open(cert, cert_len, claim_key)) return false;

  tg_writer w;
  tg_message reply;
  begin(w, TG_ENROLL, 3);
  tg_write_text(&w, 0, serial());
  tg_write_text(&w, 1, hardware);
  tg_write_bytes(&w, 2, point, sizeof(point));
  bool ok = exchange(w, reply);
  close();
  if (!ok) return false;
  const uint8_t *der, *key;
  const char *id;
  size_t der_len, key_len, id_len;
  char named[TG_IDENTITY_MAX + 1];
  if (reply.type != TG_ENROLLED || !tg_read_text(&reply, 0, &id, &id_len) || !tg_read_bytes(&reply, 1, &der, &der_len) ||
      der_len > sizeof(state.cert) || tg_der_cert_public_key(der, der_len, &key, &key_len) || key_len != sizeof(point) ||
      memcmp(key, point, sizeof(point)) || tg_identity_from_cert(der, der_len, named, sizeof(named)) ||
      strlen(named) != id_len || memcmp(named, id, id_len)) return fail("the server sent a wrong certificate");
  memcpy(state.cert, der, der_len);
  state.cert_len = der_len;
  return save();
}

bool FuotaTracegale::report(uint32_t image_ref, uint8_t outcome) {
  tg_writer w;
  begin(w, TG_IMG_RESULT, 2);
  tg_write_uint(&w, 0, image_ref);
  tg_write_uint(&w, 1, outcome);
  return acknowledged(w);
}

// --- logs and crashes ---

void FuotaTracegale::write_build_id(tg_writer &w, uint32_t key) {
  const uint8_t *id = fuota_build_id();
  tg_write_bytes(&w, key, id ? id : buffer, id ? FUOTA_BUILD_ID_SIZE : 0);
}

static const char *explain_crash(uint32_t cfsr) {
  if (cfsr & 0x02000000) return "division by zero";
  if (cfsr & 0x01000000) return "unaligned access";
  if (cfsr & 0x00010000) return "undefined instruction";
  if (cfsr & 0x00060000) return "jump to a wrong address";
  if (cfsr & 0x00001010) return "stack overflow";
  if (cfsr & 0x00000101) return "jump to a wrong address";
  if (cfsr & 0x00000082) return "access to a wrong address";
  if (cfsr & 0x0000FF00) return "bus error";
  return "fault";
}

void FuotaTracegale::note_crash() {
  const fuota_crash *crash = fuota_crash_kept();
  if (!crash) return;
  LOG_ERR("restarted after a crash: %s 0x%08lX, in the code at 0x%08lX, called from 0x%08lX", explain_crash(crash->cfsr),
          (unsigned long)crash->address, (unsigned long)crash->pc, (unsigned long)crash->lr & ~1ul);
}

// What the sketch has measured, and in the first message what the library measures by itself.
bool FuotaTracegale::send_metrics() {
  const uint32_t MOST = 1400, MOST_OF_A_KIND = 128;  // in one message
  const uint32_t uptime = fuota_uptime() / 1000;
  fuota_metric *next = fuota_metric_first();
  bool is_first = true;
  do {
    fuota_metric *from = next;
    uint32_t count[2] = {}, size = 0;  // of gauges and counters
    for (; next; next = next->next) {
      size += strlen(next->name) + 7;
      if (size > MOST || count[next->is_counter] == MOST_OF_A_KIND) break;
      if (fuota_metric_take(next)) count[next->is_counter]++;
    }
    tg_writer w;
    begin(w, TG_METRICS, 1 + is_first + !!count[0] + !!count[1]);
    tg_write_uint(&w, 0, uptime - last_metrics);
    if (is_first) {
      tg_write_map(&w, 1, 6);
      tg_write_uint(&w, 1, uptime);
      tg_write_uint(&w, 2, fuota_heap_free());
      tg_write_uint(&w, 3, fuota_heap_low());
      tg_write_uint(&w, 4, fuota_stack_low());
      tg_write_uint(&w, 8, failed_since_metrics);
      tg_write_uint(&w, 9, hello_ms);
    }
    for (int kind = 0; kind < 2; kind++) {
      if (!count[kind]) continue;
      tg_write_array(&w, 2 + kind, count[kind] * 2);
      for (fuota_metric *metric = from; metric != next; metric = metric->next) {
        if (!metric->is_sending || metric->is_counter != kind) continue;
        tg_write_item_text(&w, metric->name);
        tg_write_item_int(&w, metric->sent);
      }
    }
    bool ok = acknowledged(w);
    // What the server is there for, but refuses, is dropped: it would refuse it for ever.
    bool is_done = ok || (error_code && error_code != TG_WIRE_ERR_RATE_LIMITED && error_code != TG_WIRE_ERR_SERVER_BUSY);
    for (fuota_metric *metric = from; metric != next; metric = metric->next) fuota_metric_done(metric, is_done);
    if (is_done && is_first) failed_since_metrics = 0;
    if (!ok) {
      if (!error_code) return false;
      if (is_done) last_metrics = uptime;
      retry_after = 0;
      problem = "";
      return true;
    }
    is_first = false;
  } while (next);
  last_metrics = uptime;
  return true;
}

// If the connection is lost here, the next check-in asks for an update before it tries again:
// a report that never gets through must not keep an update away.
bool FuotaTracegale::send_reports() {
  reports_lost = !(send_crash() && send_metrics() && send_logs());
  return !reports_lost;
}

bool FuotaTracegale::send_logs() {
  const uint32_t MOST = 1400;  // in one message
  for (;;) {
    fuota_log_record record;
    uint32_t count = 0, position = 0, size = 0, last = 0, dropped = fuota_log_dropped();
    while (fuota_log_next(&position, &record)) {
      size += record.length + strlen(record.module) + 26;
      if (size > MOST) break;
      last = record.number;
      count++;
    }
    if (!count) return true;
    tg_writer w;
    begin(w, TG_LOGS, dropped ? 4 : 3);
    tg_write_uint(&w, 0, boot_number);
    tg_write_uint64(&w, 1, fuota_uptime());
    tg_write_array(&w, 2, count);
    position = 0;
    for (uint32_t i = 0; i < count && fuota_log_next(&position, &record); i++) {
      tg_write_item_array(&w, 5);
      tg_write_item_int(&w, record.number);
      tg_write_item_uint64(&w, record.uptime);
      tg_write_item_int(&w, record.level);
      tg_write_item_text(&w, record.module);
      tg_write_item_textn(&w, record.text, record.length);
    }
    if (dropped) tg_write_uint(&w, 3, dropped);
    if (!acknowledged(w)) {
      if (!error_code) return false;
      // The server is there, but does not take them. That must not stop an update.
      if (error_code != TG_WIRE_ERR_RATE_LIMITED && error_code != TG_WIRE_ERR_SERVER_BUSY) fuota_log_remove(last, dropped);
      retry_after = 0;
      problem = "";
      return true;
    }
    fuota_log_remove(last, dropped);
  }
}

bool FuotaTracegale::transfer(tg_writer &w, uint32_t &id, uint32_t &offset, uint32_t &most, bool &complete) {
  tg_message reply;
  if (!exchange(w, reply)) return false;
  return (reply.type == TG_XFER_STATUS && tg_read_uint(&reply, 0, &id) && tg_read_uint(&reply, 1, &offset) &&
          tg_read_uint(&reply, 2, &most) && tg_read_bool(&reply, 3, &complete)) || fail(explain(S76_ERR_BAD_REPLY));
}

// The server decodes it with the .elf file of the same build.
bool FuotaTracegale::send_crash() {
  const fuota_crash *crash = fuota_crash_kept();
  if (!crash) return true;
  static const uint8_t no_id[FUOTA_BUILD_ID_SIZE] = {};
  bool has_id = memcmp(crash->build_id, no_id, sizeof(no_id));
  uint8_t sha[32];
  sha256((uint32_t)(uintptr_t)crash->data, crash->length, sha);
  say("sending the crash report");
  tg_writer w;
  uint32_t id, offset, most;
  bool complete;
  begin(w, TG_XFER_START, has_id ? 4 : 3);
  tg_write_uint(&w, 0, TG_XFER_KIND_COREDUMP);
  tg_write_uint(&w, 1, crash->length);
  tg_write_bytes(&w, 2, sha, sizeof(sha));
  if (has_id) tg_write_bytes(&w, 3, crash->build_id, sizeof(crash->build_id));
  bool ok = transfer(w, id, offset, most, complete);
  for (int i = 0; ok && !complete && i < 100; i++) {
    if (offset >= crash->length || !most) return fail(explain(S76_ERR_BAD_REPLY));
    uint32_t size = crash->length - offset;
    if (size > most) size = most;
    if (size > 1024) size = 1024;
    begin(w, TG_XFER_CHUNK, 3);
    tg_write_uint(&w, 0, id);
    tg_write_uint(&w, 1, offset);
    tg_write_bytes(&w, 2, crash->data + offset, size);
    ok = transfer(w, id, offset, most, complete);
  }
  if (ok && complete) {
    say("the crash report is sent");
    fuota_crash_forget();
    return true;
  }
  if (ok || !error_code) return ok ? fail(explain(S76_ERR_BAD_REPLY)) : false;
  // The server is there, but does not take it. That must not stop an update.
  if (error_code == TG_WIRE_ERR_TOO_LARGE || error_code == TG_WIRE_ERR_UNSUPPORTED_KIND) fuota_crash_forget();
  say("the server did not take the crash report");
  retry_after = 0;
  problem = "";
  return true;
}

// Notes how the update ended; settle() tells the server.
bool FuotaTracegale::conclude(uint8_t outcome) {
  say("%s", explain_outcome(outcome));
  state.phase = RESULT;
  state.outcome = outcome;
  if (outcome != INSTALLED) state.failures++;
  total = 0;
  return save();
}

// What became of an update that was to be installed by the last restart?
bool FuotaTracegale::settle() {
  if (state.phase == INSTALLING && !FUOTA.pending()) {
    // An encrypted one is known by its id. A sketch from before 0.16.0 did not note that.
    uint8_t sha[32], id[32];
    sha256(FUOTA_SLOT0, state.size, sha);
    if (!memcmp(sha, state.sha, 32) || (image_id(FUOTA_SLOT0, state.size, id) && !memcmp(id, state.id, 32))) {
      if (FUOTA.on_trial()) return true;  // not known yet
      if (!conclude(INSTALLED)) return false;
    } else {
      // MCUboot erases an image that it refuses, and gives back one that ran.
      bool there = *(const uint32_t *)UPDATE == FUOTA_IMAGE || *(const uint32_t *)FUOTA_SLOT1 == FUOTA_IMAGE;
      if (!conclude(there ? REVERTED : NOT_STARTED)) return false;
    }
  }
  if (state.phase == RESULT) {
    if (!report(state.image_ref, state.outcome)) return false;
    state.phase = IDLE;
    return save();
  }
  return true;
}

bool FuotaTracegale::update(uint32_t max_seconds) {
  tg_writer w;
  tg_message reply;
  begin(w, TG_IMG_CHECK, 3);
  tg_write_text(&w, 0, FUOTA.firmware_version());
  write_build_id(w, 1);
  tg_write_text(&w, 2, hardware);
  if (!exchange(w, reply)) return false;
  if (reply.type == TG_ACK) {
    say("no update");
    return true;
  }
  uint32_t ref, size, kind;
  const uint8_t *sha;
  size_t sha_len;
  if (reply.type != TG_IMG_OFFER || !tg_read_uint(&reply, 0, &ref) || !tg_read_uint(&reply, 1, &size) ||
      !tg_read_uint(&reply, 2, &kind)) return fail(explain(S76_ERR_BAD_REPLY));
  if (kind != 0 || size > FUOTA.MAX_SIZE) {
    uint8_t outcome = kind ? UNSUPPORTED_KIND : TOO_LARGE;
    say("%s", explain_outcome(outcome));
    return report(ref, outcome);
  }
  if (!tg_read_bytes(&reply, 5, &sha, &sha_len) || sha_len != 32) return fail(explain(S76_ERR_BAD_REPLY));

  if (memcmp(sha, state.sha, 32) || size != state.size) {
    uint8_t running[32];
    sha256(FUOTA_SLOT0, size, running);
    if (!memcmp(running, sha, 32)) {
      say("this update is already installed");
      return report(ref, INSTALLED);
    }
    memcpy(state.sha, sha, 32);
    state.size = size;
    state.failures = 0;
    state.phase = IDLE;
  } else if (state.phase == IDLE) {
    // It was here before. One that can never work, or failed three times, is not tried again.
    if (state.outcome == INSTALLED) return report(ref, INSTALLED);
    if (state.failures >= 3 || (state.outcome >= TOO_LARGE && state.outcome <= DOWNGRADE)) {
      say("this update failed before, so it is not tried again: %s", explain_outcome(state.outcome));
      return report(ref, state.outcome);
    }
  }
  if (state.phase != DOWNLOADING) state.checkpoint = 0;
  if (state.phase != DOWNLOADING || state.image_ref != ref) {
    state.phase = DOWNLOADING;
    state.image_ref = ref;
    if (!save()) return false;
  }
  total = size;
  bool ok = download(max_seconds);
  // What is in flash now need not come again.
  uint32_t reached = FUOTA.written() / FUOTA_SECTOR * FUOTA_SECTOR;
  if (state.phase == DOWNLOADING && reached > state.checkpoint) {
    state.checkpoint = reached;
    save();
  }
  return ok;
}

bool FuotaTracegale::download(uint32_t max_seconds) {
  uint32_t from = millis();
  if (!FUOTA.begin(state.size, state.checkpoint)) {
    if (!state.checkpoint) return fail(FUOTA.error());
    state.checkpoint = 0;  // something else has used slot1
    if (!FUOTA.begin(state.size)) return fail(FUOTA.error());
  }
  say("%s an update of %lu KB", state.checkpoint ? "going on with" : "downloading", (unsigned long)(state.size + 1023) / 1024);
  uint32_t shown = FUOTA.written() * 10ull / state.size;
  while (FUOTA.written() < state.size) {
    if (millis() - from >= max_seconds * 1000) {
      say("out of time, going on at the next check-in");
      retry_after = 10;
      return true;
    }
    uint32_t at = FUOTA.written(), want = state.size - at, offset;
    if (want > sizeof(buffer) - DATA_OVERHEAD) want = sizeof(buffer) - DATA_OVERHEAD;
    if (piece_max && want > piece_max) want = piece_max;
    tg_writer w;
    tg_message reply;
    const uint8_t *data;
    size_t len;
    begin(w, TG_IMG_GET, 3);
    tg_write_uint(&w, 0, state.image_ref);
    tg_write_uint(&w, 1, at);
    tg_write_uint(&w, 2, want);
    if (!exchange(w, reply)) {
      // A restart of the modem says nothing about the network.
      if ((last_result == S76_ERR_TIMEOUT || last_result == S76_ERR_CONN_LOST) && want > SMALL_PIECE &&
          !mqtt.modem_restarted) {
        piece_max = SMALL_PIECE;
        say("a %lu-byte piece never arrived whole: asking for 1 KB at a time from now on", (unsigned long)want);
      }
      return false;
    }
    if (reply.type != TG_IMG_DATA || !tg_read_uint(&reply, 1, &offset) || offset != at ||
        !tg_read_bytes(&reply, 2, &data, &len) || !len || len > want) return fail(explain(S76_ERR_BAD_REPLY));
    if (at == 0) {
      uint32_t magic;
      memcpy(&magic, data, 4);
      if (len < 32 || magic != FUOTA_IMAGE) return conclude(NOT_AN_IMAGE) && settle();
      if (len >= FUOTA_LAYOUT_UPDATE + 16 && fuota_layout(data + FUOTA_LAYOUT_UPDATE) != FUOTA_SLOT_KB) {
        say(FUOTA_OTHER_LAYOUT);
        return conclude(TOO_LARGE) && settle();  // for which the web app says to check the hardware name
      }
      if (older(data + 20, (const uint8_t *)FUOTA_SLOT0 + 20)) return conclude(DOWNGRADE) && settle();
    }
    if (!FUOTA.write(data, len)) {
      fail(FUOTA.error());
      return conclude(STORAGE) && settle();
    }
    uint32_t tenths = FUOTA.written() * 10ull / state.size;
    if (tenths > shown) say("%lu%%", (unsigned long)(shown = tenths) * 10);
    if (FUOTA.written() - state.checkpoint >= CHECKPOINT + FUOTA_SECTOR) {
      state.checkpoint = FUOTA.written() / FUOTA_SECTOR * FUOTA_SECTOR;
      if (!save()) return false;
    }
  }
  uint8_t sha[32];
  sha256(UPDATE, state.size, sha);
  if (memcmp(sha, state.sha, 32)) return conclude(DAMAGED) && settle();
  if (!signed_for_this_board(UPDATE, state.size)) {
    say("the update is signed with another key than this board has. Upload over USB once with your key");
    state.failures = 2;  // with this one 3: trying again cannot help
    return conclude(NOT_STARTED) && settle();
  }
  if (!opens_on_this_board(UPDATE, state.size)) {
    say("the update is encrypted, and this board does not have the key for it. Upload over USB once with your encryption key");
    state.failures = 2;
    return conclude(NOT_STARTED) && settle();
  }
  if (!image_id(UPDATE, state.size, state.id)) return conclude(NOT_AN_IMAGE) && settle();
  // Noted first: after a power cut in between it counts as not started, and is tried again.
  state.phase = INSTALLING;
  total = 0;
  if (!save()) return false;
  if (!FUOTA.finish()) return fail(FUOTA.error());
  const uint8_t *version = (const uint8_t *)UPDATE + 20;  // in MCUboot's header
  say("version %u.%u.%u is complete, and is installed at the next restart", version[0], version[1], version[2] | version[3] << 8);
  if (!memcmp(version, (const uint8_t *)FUOTA_SLOT0 + 20, 8)) say("it has the same number as this version: raise FIRMWARE_VERSION for every update");
  return true;
}

// --- check-in ---

const char *FuotaTracegale::tls_version() {
  if (!link) return "the modem's own";
  return link->port->tls_version ? link->port->tls_version : "the sketch's own";
}

// With the interval of now, so that a new one counts at once.
bool FuotaTracegale::due() { return millis() - last_try >= (waits_interval ? interval_seconds * 1000 : wait_ms); }

// The network, or a modem that starts, may need longer than the watchdog allows.
void FuotaTracegale::extend_trial() {
  if (!FUOTA.on_trial() || millis() >= TRIAL_MS) return;
  __disable_irq();
  fuota_watchdog(FUOTA.TRIAL_SECONDS);
  __enable_irq();
}

bool FuotaTracegale::check_in(uint32_t max_seconds) {
  problem = "";
  retry_after = 0;
  pending_update = false;
  extend_trial();
  if (!introduced) say("FUOTA %s, encryption: %s", FUOTA.library_version(), tls_version());
  introduced = true;
  say("checking in");
  bool ok = start() && run(max_seconds);
  if (echo) {
    char reply[32];
    command("ATE1", reply, sizeof(reply));
    echo = false;
  }
  if (ok) problem = "";  // of a first try that was not the last
  failed = ok ? 0 : failed + 1;
  if (!ok) failed_since_metrics++;
  uint32_t wait = ok ? interval_seconds : 60u << (failed > 6 ? 5 : failed - 1);
  if (wait > interval_seconds) wait = interval_seconds;
  waits_interval = ok && !retry_after && !FUOTA.on_trial();
  if (FUOTA.on_trial() && wait > 60) wait = 60;
  // A random part, so that many boards do not all come back at the same moment after an outage:
  // up to a quarter sooner or later, but never sooner than the server asked for.
  if (retry_after) {
    wait = retry_after < 86400 ? retry_after : 86400;
    wait += Entropy.random(wait / 4 + 1);
  } else if (!ok) {
    wait = wait - wait / 4 + Entropy.random(wait / 2 + 1);
  }
  wait_ms = wait * 1000;
  last_try = millis();
  if (!ok) say("%s. Next try in %lu s", problem, (unsigned long)wait);
  return ok;
}

// A sketch's own code may count on the modem's echo, so it is turned on again at the end.
bool FuotaTracegale::modem_answers() {
  char reply[64];
  bool answers = false;
  for (int i = 0; i < 3 && !answers; i++) answers = command("AT", reply, sizeof(reply));
  if (!answers) return fail(explain(S76_ERR_NO_REPLY));
  echo = command("AT", reply, sizeof(reply)) && !strncmp(reply, "AT\r", 3);
  imei[0] = 0;
  if (command("AT+CGSN", reply, sizeof(reply))) {
    for (const char *p = reply; *p && !imei[0]; p++) {
      if (strspn(p, "0123456789") == 15) memcpy(imei, p, 15), imei[15] = 0;
    }
  }
  return true;
}

// Connects as this device, and tells the server about it.
bool FuotaTracegale::hello() {
  uint32_t from = millis();
  if (!open(state.cert, state.cert_len, state.key)) return false;
  tg_writer w;
  begin(w, TG_HELLO, 5);
  tg_write_text(&w, 0, FUOTA.firmware_version());
  write_build_id(w, 1);
  tg_write_text(&w, 2, hardware);
  tg_write_uint(&w, 3, fuota_restart_reason());
  tg_write_uint(&w, 4, sizeof(buffer));
  bool ok = acknowledged(w);
  hello_ms = millis() - from;
  if (!ok) close();
  return ok;
}

// The same, but first it joins a server that does not know this board.
bool FuotaTracegale::introduce() {
  if (!state.cert_len && !join()) return false;
  if (origin != ELSEWHERE) {
    if (hello()) return true;
    if (origin == HERE) return false;
    // An identity that an older version has left does not say which server it is from. It was not taken here. That can have
    // other reasons, too, and then the server gives the same certificate again. But without a network there is no point in asking.
    if (last_result == S76_ERR_NO_REPLY || last_result == S76_ERR_NOT_REGISTERED || last_result == S76_ERR_DNS) return false;
  }
  const char *why = problem;
  if (join()) return hello();
  if (origin == UNKNOWN) {
    if (!error_code) problem = why;  // the server said nothing better
    return false;
  }
  // Without a valid token the old identity may still do: if only the server's name has changed.
  if (has_token && error_code != TG_WIRE_ERR_NOT_AUTHORIZED) return false;
  why = problem;
  if (hello()) return true;
  problem = why;
  return false;
}

bool FuotaTracegale::run(uint32_t max_seconds) {
  if (!link && !modem_answers()) return false;
  if (!introduce()) return false;
  bool ok = true, update_first = reports_lost;
  say("connected as %s, with firmware %s", device_id(), FUOTA.firmware_version());
  fuota_restart_reported();
  if (confirm_when_online && !FUOTA.confirm()) ok = fail(FUOTA.error());
  if (ok && !FUOTA.on_trial()) stay();
  ok = ok && settle() && (update_first || send_reports());
  if (ok && !pending_update) say("no update");
  if (ok && pending_update && !FUOTA.pending() && !FUOTA.on_trial()) ok = update(max_seconds);
  if (ok && update_first) ok = send_reports();
  close();
  return ok;
}
