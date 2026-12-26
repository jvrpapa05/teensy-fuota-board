// Copyright (c) 2026 PHITES, https://innotech.ph. SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
#include "FuotaSMP.h"
#include "fuota_flash.h"
#include "zcbor/zcbor_encode.h"
#include "zcbor/zcbor_decode.h"
#include "zcbor/zcbor_bulk.h"

// Result codes of SMP
enum { FAILED = 1, INVALID = 3, BAD_STATE = 6, NOT_SUPPORTED = 8 };
enum { READ = 0, WRITE = 2 };
static const uint32_t HEADER = 8;

// --- The serial form: lines of base64, the first beginning 06 09, the others 04 14.
// Together they hold a length, the packet and a CRC-16.

static int sextet(char c) {
  if (c >= 'A' && c <= 'Z') return c - 'A';
  if (c >= 'a' && c <= 'z') return c - 'a' + 26;
  if (c >= '0' && c <= '9') return c - '0' + 52;
  return c == '+' ? 62 : c == '/' ? 63 : -1;
}

static uint16_t crc16(const uint8_t *p, uint32_t len) {
  uint16_t crc = 0;
  while (len--) {
    crc ^= *p++ << 8;
    for (int i = 0; i < 8; i++) crc = crc & 0x8000 ? crc << 1 ^ 0x1021 : crc << 1;
  }
  return crc;
}

void FuotaSMP::poll() {
  while (io.available() > 0) {
    char c = io.read();
    if (c == '\n') {
      line_done();
      line_len = 0;
    } else if (line_len < sizeof(line)) {
      line[line_len++] = c;
    }
  }
}

void FuotaSMP::line_done() {
  if (line_len && line[line_len - 1] == '\r') line_len--;
  if (line_len < 2 || line_len == sizeof(line)) return;
  if (line[0] == 6 && line[1] == 9) {
    in_packet = true;
    packet_len = 0;
  } else if (!(in_packet && line[0] == 4 && line[1] == 20)) {
    return;
  }
  for (uint32_t i = 2; i + 4 <= line_len; i += 4) {
    int v[4], pad = 0;
    for (int k = 0; k < 4; k++) {
      v[k] = sextet(line[i + k]);
      if (v[k] < 0) {
        if (line[i + k] != '=' || k < 2) {
          in_packet = false;
          return;
        }
        v[k] = 0;
        pad++;
      }
    }
    if (packet_len + 3 > sizeof(packet)) {
      in_packet = false;
      return;
    }
    uint32_t bits = v[0] << 18 | v[1] << 12 | v[2] << 6 | v[3];
    packet[packet_len] = bits >> 16;
    packet[packet_len + 1] = bits >> 8;
    packet[packet_len + 2] = bits;
    packet_len += 3 - pad;
  }
  if (packet_len < 2) return;
  uint32_t want = 2 + (packet[0] << 8 | packet[1]);
  if (packet_len < want) return;
  in_packet = false;
  // A CRC over data and its own CRC is zero.
  if (packet_len == want && want >= 2 + HEADER + 2 && crc16(packet + 2, want - 2) == 0) request();
}

void FuotaSMP::respond(uint32_t len) {
  static const char digits[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
  uint16_t crc = crc16(packet + 2, len);
  packet[0] = (len + 2) >> 8;
  packet[1] = len + 2;
  packet[2 + len] = crc >> 8;
  packet[3 + len] = crc;
  uint32_t total = len + 4;
  for (uint32_t at = 0; at < total;) {
    char out[128];
    uint32_t n = 0;
    out[n++] = at ? 4 : 6;
    out[n++] = at ? 20 : 9;
    while (at < total && n + 4 < sizeof(out)) {
      uint32_t left = total - at;
      uint32_t bits = packet[at] << 16 | (left > 1 ? packet[at + 1] << 8 : 0) | (left > 2 ? packet[at + 2] : 0);
      out[n++] = digits[bits >> 18];
      out[n++] = digits[bits >> 12 & 63];
      out[n++] = left > 1 ? digits[bits >> 6 & 63] : '=';
      out[n++] = left > 2 ? digits[bits & 63] : '=';
      at += left > 3 ? 3 : left;
    }
    out[n++] = '\n';
    io.write((const uint8_t *)out, n);
  }
  io.flush();
}

// --- The requests ---

void FuotaSMP::request() {
  static uint8_t out[512];
  uint8_t *head = packet + 2;
  uint32_t body_len = head[2] << 8 | head[3], group = head[4] << 8 | head[5];
  uint32_t got = (packet[0] << 8 | packet[1]) - 2 - HEADER, len = 0;
  uint8_t op = head[0] & 7;
  if (body_len != got || (op != READ && op != WRITE)) return;
  if (group == 0) len = os_group(head + HEADER, body_len, out, sizeof(out));
  if (group == 1) len = image_group(head + HEADER, body_len, out, sizeof(out));
  if (!len) {
    ZCBOR_STATE_E(z, 1, out, sizeof(out), 1);
    zcbor_map_start_encode(z, 1);
    zcbor_tstr_put_lit(z, "rc");
    zcbor_uint32_put(z, NOT_SUPPORTED);
    zcbor_map_end_encode(z, 1);
    len = z->payload - out;
  }
  head[0] += 1;  // the response to it
  head[2] = len >> 8;
  head[3] = len;
  memcpy(head + HEADER, out, len);
  respond(HEADER + len);
  if (restart_after) FUOTA.restart();
}

// {"rc": code, "rsn": why}
static uint32_t answer(uint8_t *out, uint32_t space, uint32_t code, const char *why = nullptr) {
  ZCBOR_STATE_E(z, 1, out, space, 1);
  zcbor_map_start_encode(z, 2);
  zcbor_tstr_put_lit(z, "rc");
  zcbor_uint32_put(z, code);
  if (why) {
    zcbor_tstr_put_lit(z, "rsn");
    zcbor_tstr_put_term(z, why, 64);
  }
  return zcbor_map_end_encode(z, 2) ? z->payload - out : 0;
}

uint32_t FuotaSMP::os_group(const uint8_t *body, uint32_t len, uint8_t *out, uint32_t space) {
  const uint8_t op = packet[2] & 7, command = packet[2 + 7];
  if (command == 0) {  // echo
    zcbor_string text = {};
    size_t found;
    ZCBOR_STATE_D(d, 2, body, len, 1, 0);
    zcbor_map_decode_key_val keys[] = {ZCBOR_MAP_DECODE_KEY_DECODER("d", zcbor_tstr_decode, &text)};
    if (zcbor_map_decode_bulk(d, keys, 1, &found) || !found) return answer(out, space, INVALID);
    ZCBOR_STATE_E(z, 1, out, space, 1);
    bool ok = zcbor_map_start_encode(z, 1) && zcbor_tstr_put_lit(z, "r") && zcbor_tstr_encode(z, &text) &&
              zcbor_map_end_encode(z, 1);
    return ok ? z->payload - out : answer(out, space, INVALID, "too long");
  }
  if (command == 5 && op == WRITE) {  // reset
    restart_after = true;
    return answer(out, space, 0);
  }
  if (command == 6 && op == READ) {  // how large requests may be
    ZCBOR_STATE_E(z, 1, out, space, 1);
    zcbor_map_start_encode(z, 2);
    zcbor_tstr_put_lit(z, "buf_size");
    zcbor_uint32_put(z, PACKET_SIZE);
    zcbor_tstr_put_lit(z, "buf_count");
    zcbor_uint32_put(z, 1);
    return zcbor_map_end_encode(z, 2) ? z->payload - out : 0;
  }
  return 0;
}

static uint32_t load32(uint32_t addr) {
  uint32_t v;
  memcpy(&v, (const void *)(uintptr_t)addr, 4);
  return v;
}

// The SHA-256 that identifies the image at addr, or null if there is no whole image.
static const uint8_t *image_hash(uint32_t addr, uint32_t limit) {
  if (load32(addr) != FUOTA_IMAGE) return nullptr;
  uint32_t header_len = load32(addr + 8) & 0xFFFF, size = load32(addr + 12);
  if (size > FUOTAClass::MAX_SIZE) return nullptr;
  uint32_t at = addr + header_len + size, info = load32(at);
  if ((info & 0xFFFF) != 0x6907) return nullptr;
  uint32_t end = at + (info >> 16);
  if (end > limit) return nullptr;
  for (at += 4; at + 4 <= end; at += 4 + (load32(at) >> 16)) {
    if (load32(at) == (32u << 16 | 0x10)) return (const uint8_t *)(uintptr_t)(at + 4);
  }
  return nullptr;
}

// The update in slot1, or the version that was replaced, which MCUboot puts at its start.
static uint32_t other_image() {
  return load32(FUOTA_SLOT1) == FUOTA_IMAGE ? FUOTA_SLOT1 : FUOTA_SLOT1 + FUOTA_SECTOR;
}

static const uint8_t *other_hash() {
  return image_hash(other_image(), FUOTA_SLOT1 + FUOTA_SLOT_SIZE);
}

static void put_image(zcbor_state_t *z, uint32_t slot, uint32_t addr, const uint8_t *hash, bool pending,
                     bool confirmed) {
  char version[24];
  const uint8_t *v = (const uint8_t *)(uintptr_t)addr + 20;
  snprintf(version, sizeof(version), "%u.%u.%u", v[0], v[1], v[2] | v[3] << 8);
  zcbor_string h = {hash, 32};
  zcbor_map_start_encode(z, 8);
  zcbor_tstr_put_lit(z, "slot");
  zcbor_uint32_put(z, slot);
  zcbor_tstr_put_lit(z, "version");
  zcbor_tstr_put_term(z, version, sizeof(version));
  zcbor_tstr_put_lit(z, "hash");
  zcbor_bstr_encode(z, &h);
  zcbor_tstr_put_lit(z, "bootable");
  zcbor_bool_put(z, true);
  zcbor_tstr_put_lit(z, "pending");
  zcbor_bool_put(z, pending);
  zcbor_tstr_put_lit(z, "confirmed");
  zcbor_bool_put(z, confirmed);
  zcbor_tstr_put_lit(z, "active");
  zcbor_bool_put(z, slot == 0);
  zcbor_map_end_encode(z, 8);
}

static uint32_t list_images(uint8_t *out, uint32_t space) {
  const uint8_t *running = image_hash(FUOTA_SLOT0, FUOTA_SLOT0 + FUOTA_SLOT_SIZE), *other = other_hash();
  ZCBOR_STATE_E(z, 3, out, space, 1);
  zcbor_map_start_encode(z, 1);
  zcbor_tstr_put_lit(z, "images");
  zcbor_list_start_encode(z, 2);
  if (running) put_image(z, 0, FUOTA_SLOT0, running, false, !FUOTA.on_trial());
  if (other) put_image(z, 1, other_image(), other, FUOTA.pending(), false);
  zcbor_list_end_encode(z, 2);
  return zcbor_map_end_encode(z, 1) ? z->payload - out : 0;
}

uint32_t FuotaSMP::image_group(const uint8_t *body, uint32_t len, uint8_t *out, uint32_t space) {
  const uint8_t op = packet[2] & 7, command = packet[2 + 7];
  size_t found;
  ZCBOR_STATE_D(d, 2, body, len, 1, 0);
  if (!FUOTA.available()) return answer(out, space, BAD_STATE, "not started by MCUboot");

  if (command == 0 && op == READ) return list_images(out, space);

  if (command == 0) {  // {"hash": which, "confirm": false: try it once, true: keep it}
    zcbor_string hash = {};
    bool confirm = false;
    zcbor_map_decode_key_val keys[] = {
      ZCBOR_MAP_DECODE_KEY_DECODER("hash", zcbor_bstr_decode, &hash),
      ZCBOR_MAP_DECODE_KEY_DECODER("confirm", zcbor_bool_decode, &confirm),
    };
    if (zcbor_map_decode_bulk(d, keys, 2, &found)) return answer(out, space, INVALID);
    const uint8_t *running = image_hash(FUOTA_SLOT0, FUOTA_SLOT0 + FUOTA_SLOT_SIZE), *other = other_hash();
    bool is_running = !hash.len || (hash.len == 32 && running && !memcmp(hash.value, running, 32));
    bool is_other = hash.len == 32 && other && !memcmp(hash.value, other, 32);
    if (confirm && is_running) {
      if (!FUOTA.confirm()) return answer(out, space, FAILED, FUOTA.error());
    } else if (is_other && confirm) {
      // Without a trial there would be no way back.
      return answer(out, space, BAD_STATE, "it must run on trial first");
    } else if (is_other) {
      if (!FUOTA.pending() && !FUOTA.finish()) return answer(out, space, BAD_STATE, FUOTA.error());
    } else {
      return answer(out, space, INVALID, "no such image");
    }
    return list_images(out, space);
  }

  if (command == 1 && op == WRITE) {  // {"off", "data", and at first "len", "image"}
    zcbor_string data = {};
    uint32_t offset = 0xFFFFFFFF, size = 0, image = 0;
    zcbor_map_decode_key_val keys[] = {
      ZCBOR_MAP_DECODE_KEY_DECODER("off", zcbor_uint32_decode, &offset),
      ZCBOR_MAP_DECODE_KEY_DECODER("data", zcbor_bstr_decode, &data),
      ZCBOR_MAP_DECODE_KEY_DECODER("len", zcbor_uint32_decode, &size),
      ZCBOR_MAP_DECODE_KEY_DECODER("image", zcbor_uint32_decode, &image),
    };
    if (zcbor_map_decode_bulk(d, keys, 4, &found) || offset == 0xFFFFFFFF) return answer(out, space, INVALID);
    if (image) return answer(out, space, INVALID, "there is only image 0");
    if (offset == 0 && !FUOTA.begin(size)) return answer(out, space, BAD_STATE, FUOTA.error());
    // A repeated or early piece is not taken; the answer says where to go on.
    if (offset == FUOTA.written() && !FUOTA.write(data.value, data.len)) {
      return answer(out, space, FAILED, FUOTA.error());
    }
    ZCBOR_STATE_E(z, 1, out, space, 1);
    zcbor_map_start_encode(z, 2);
    zcbor_tstr_put_lit(z, "rc");
    zcbor_uint32_put(z, 0);
    zcbor_tstr_put_lit(z, "off");
    zcbor_uint32_put(z, FUOTA.written());
    return zcbor_map_end_encode(z, 2) ? z->payload - out : 0;
  }
  return 0;
}
