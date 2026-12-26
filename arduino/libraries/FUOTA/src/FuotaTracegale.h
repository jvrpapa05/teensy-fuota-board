// Copyright (c) 2026 PHITES, https://innotech.ph. SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Updates from a Tracegale server, over a cellular modem that the sketch may use as well.
//
//   #include "tracegale_conf.h"   // made from tracegale.conf and tracegale_token.h, next to the sketch
//   FuotaTracegale tracegale(Serial7, TRACEGALE_CONF);
//
//   // in loop(), at a moment when nothing else uses the modem:
//   if (tracegale.due()) tracegale.check_in();
//   if (tracegale.update_ready()) FUOTA.restart();
//
// With a serial port the modem is a SIM7600, which the library has a driver for. For any other,
// or Ethernet or Wi-Fi, see FuotaPort.h.
//
// check_in() does everything before it returns: some 10 s, or minutes with an update. It
// expects a modem that is on, at the speed the sketch has set, with its APN. It changes
// TLS context 1 and uses the modem's AT+CCH... service; HTTP, MQTT (AT+CMQTT...) and TLS
// context 0 stay as they were.
//
// A check-in also sends what LOG_ERR(), LOG_WRN() and LOG_INF() have noted (FuotaLog.h), your
// own measurements (FuotaMetrics.h), and the last crash, if there was one.
//
// A new version is confirmed once the server has answered it. If that does not happen
// within 15 to 20 minutes, the old one comes back.
#pragma once
#include "FUOTA.h"
#include "FuotaLog.h"
#include "FuotaMetrics.h"
#include "fuota_link.h"

extern "C" {
#include "fuota_crash.h"
#include "fuota_memory.h"
#include "fuota_restart.h"
#include "tracegale/s76_mqtt.h"
#include "tracegale/wire.h"
}

class FuotaTracegale {
public:
  FuotaTracegale(Stream &modem, const char *conf) : io(&modem), conf(conf) { early(); }
  FuotaTracegale(const fuota_port &port, const char *conf) : link(fuota_port_link(&port)), conf(conf) { early(); }

  bool due();                          // it is time for the next check_in()
  bool check_in(uint32_t max_seconds = 600);       // false: see error(). A download goes on next time
  bool update_ready() { return FUOTA.pending(); }  // it will be installed by a restart

  const char *error() { return problem; }
  const char *device_id();             // as Tracegale calls it, or "" until it is enrolled
  const char *serial();                // as it is listed in the web app
  const char *tls_version();           // what does the encryption, like "Mbed TLS 4.1.2"
  uint32_t downloaded() { return total ? FUOTA.written() : 0; }
  uint32_t download_size() { return total; }  // 0 if there is no download

  // To change before the first check_in().
  uint32_t interval_seconds = 3600;
  // Must be the release's "Hardware" in the web app. Another for each flash layout, so that a board is
  // not offered an update that it cannot use.
  const char *hardware = FUOTA_SLOT_KB == 1024 ? "teensy41-more-files" : FUOTA_SLOT_KB == 3824 ? "teensy41-largest-sketch" : "teensy41";
  bool confirm_when_online = true;     // false: the sketch calls FUOTA.confirm() itself
  uint8_t &log_level = fuota_log_level;  // what is sent: LOG_LEVEL_ERR, _WRN, _INF, _DBG or _NONE
  Print *log = nullptr;                // where to report each step, such as &Serial
  void (*while_waiting)() = nullptr;   // called all the time; must not use the modem
  // Called when only a restart of the modem helps: it hangs, or an answer never came. Must
  // return with the modem usable again. Without it, the library sends AT+CRESET. Needed if
  // your modem has settings that a restart loses, such as a speed set with AT+IPR.
  void (*restart_modem)() = nullptr;

  bool test_port(Print &out);          // tries each function of a fuota_port, and says which is wrong

private:
  // What has to survive a restart, in two flash sectors in turn.
  struct State {
    uint32_t magic, count;
    uint8_t key[32];                   // the device's private key
    uint8_t have_key, phase, outcome, failures;
    uint32_t cert_len, image_ref, size, checkpoint;
    uint8_t sha[32];                   // of the update the last six fields are about
    uint8_t cert[992];
    uint8_t id[32];                    // of the same update, see image_id(); before 0.16.0 the end of cert
    uint32_t crc;
  };
  static_assert(sizeof(State) % 8 == 0, "flash is written in units of 8 bytes");

  static const uint32_t KEY_FILE_SIZE = 138;

  static void early() {
    fuota_crash_begin();
    fuota_stack_begin();
    fuota_restart_begin();
  }
  bool start();
  uint32_t enrollment(uint8_t key[33]);
  static bool key_file(const uint8_t key[32], uint8_t out[KEY_FILE_SIZE]);
  bool modem_answers();
  bool run(uint32_t max_seconds);
  bool enroll();
  bool open(const uint8_t *cert, uint32_t cert_len, const uint8_t key[32]);
  void close();
  bool reset_modem(const char *why);
  void extend_trial();
  bool exchange(tg_writer &w, tg_message &reply);
  bool acknowledged(tg_writer &w);
  bool report(uint32_t image_ref, uint8_t outcome);
  bool send_reports();
  bool send_metrics();
  bool send_logs();
  bool send_crash();
  bool transfer(tg_writer &w, uint32_t &id, uint32_t &offset, uint32_t &most, bool &complete);
  void note_crash();
  void write_build_id(tg_writer &w, uint32_t key);
  bool settle();
  bool update(uint32_t max_seconds);
  bool download(uint32_t max_seconds);
  bool conclude(uint8_t outcome);
  bool save();
  bool fail(const char *why) { problem = why; return false; }
  void say(const char *format, ...) __attribute__((format(printf, 2, 3)));
  bool command(const char *text, char *reply, uint32_t size);
  uint32_t value(const char *name, char *out, uint32_t size);
  uint32_t decoded(const char *name, uint8_t *out, uint32_t size);
  void begin(tg_writer &w, uint32_t type, uint32_t fields);

  static void io_write(void *self, const uint8_t *data, size_t len);
  static int io_read(void *self, uint32_t timeout);
  static uint32_t io_now(void *self);

  Stream *io = nullptr;                // the SIM7600, or
  FuotaLink *link = nullptr;           // what the sketch has a port for
  const char *conf;
  const char *problem = "";
  bool started = false, pending_update = false, echo = false;
  uint32_t total = 0, message_id = 0, boot_number = 0, error_code = 0;
  bool introduced = false;
  uint32_t last_try = 0, wait_ms = 0, retry_after = 0, failed = 0;
  uint32_t last_metrics = 0, failed_since_metrics = 0, hello_ms = 0;  // for send_metrics()
  bool reports_lost = false;
  // 0, or the most of the image asked for at a time: see download().
  uint32_t piece_max = 0;
  s76_result last_result = S76_OK;
  char host[128];
  uint16_t port = 0;
  uint32_t ca_len = 0;
  char imei[16] = "", filled_imei[16] = "", filled_for[S76_IDENTITY_MAX + 1] = "";
  State state;
  s76_mqtt mqtt = {};
  uint8_t ca[1024], cert[1024], buffer[4096];
};
