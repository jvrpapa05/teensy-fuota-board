// Copyright (c) 2026 PHITES, https://innotech.ph. SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Updates from a Tracegale server, over a cellular modem that the sketch may use as well.
//
//   #include "tracegale_conf.h"   // made from tracegale.conf and tracegale_board.h, next to the sketch
//   TRACEGALE_LOG(Serial);
//   TRACEGALE_INTERVAL_SECONDS(600);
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

enum fuota_transport { TRACEGALE_MQTT, TRACEGALE_HTTPS };  // each with its own port on the server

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

  // To change a setting while the sketch runs. For what it is from the start, there is a macro for each at the end of
  // this file. They count for every FuotaTracegale.
  static void set_interval_seconds(uint32_t seconds) { interval_seconds = seconds; }
  static void set_log(Print &out) { log = &out; }
  static void set_log(decltype(nullptr)) { log = nullptr; }
  static void set_log_level(uint8_t level) { fuota_log_level = level; }
  static void set_hardware(const char *name) { hardware = name; }
  static void set_transport(fuota_transport how) { transport = how; }
  static void set_confirm_when_online(bool yes) { confirm_when_online = yes; }
  static void set_while_waiting(void (*function)()) { while_waiting = function; }
  static void set_restart_modem(void (*function)()) { restart_modem = function; }

  bool test_port(Print &out);          // tries each function of a fuota_port, and says which is wrong

private:
  static inline uint32_t interval_seconds = 3600;
  // Another for each flash layout, so that a board is not offered an update that it cannot use.
  static inline const char *hardware = FUOTA_SLOT_KB == 1024 ? "teensy41-more-files" : FUOTA_SLOT_KB == 3824 ? "teensy41-largest-sketch" : "teensy41";
  static inline fuota_transport transport = TRACEGALE_MQTT;
  static inline bool confirm_when_online = true;
  static inline Print *log = nullptr;
  static inline void (*while_waiting)() = nullptr;
  static inline void (*restart_modem)() = nullptr;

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
  // Behind it since 0.27.0: whose identity this is. Older versions do not read it, and erase it when they save.
  struct Home {
    uint32_t magic, moves;             // moves: higher for the server after that one, 0 until it is confirmed
    uint8_t server[32];                // see server_id()
    uint32_t crc, unused;
  };
  static_assert(sizeof(State) % 8 == 0 && sizeof(Home) % 8 == 0, "flash is written in units of 8 bytes");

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
  bool introduce();
  bool hello();
  bool join();
  void stay();
  bool enroll();
  void server_id(uint8_t out[32]);
  static const State *newest(int place);
  static const Home *home_of(const State *state);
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
  bool started = false, pending_update = false, echo = false, waits_interval = false;
  uint32_t total = 0, message_id = 0, boot_number = 0, error_code = 0;
  bool introduced = false, has_token = false;
  uint32_t last_try = 0, wait_ms = 0, retry_after = 0, failed = 0;
  uint32_t last_metrics = 0, failed_since_metrics = 0, hello_ms = 0;  // for send_metrics()
  bool reports_lost = false;
  // 0, or the most of the image asked for at a time: see download().
  uint32_t piece_max = 0;
  s76_result last_result = S76_OK;
  char host[128];
  uint16_t mqtt_port = 0, https_port = 0;
  uint16_t port() { return transport == TRACEGALE_HTTPS ? https_port : mqtt_port; }
  uint32_t ca_len = 0;
  char imei[16] = "", filled_imei[16] = "", filled_for[S76_IDENTITY_MAX + 1] = "";
  State state;
  Home home = {};                      // what is known about the identity in state, or nothing
  int place = 0;                       // where it is stored, 0 or 1: a move uses the other one
  enum { HERE, UNKNOWN, ELSEWHERE } origin = HERE;  // is that identity from the server in conf?
  s76_mqtt mqtt = {};
  uint8_t ca[1024], cert[1024], buffer[4096];
};

// The settings, each in a line of its own at the top of the sketch. tracegale.set_...() with the same name changes one
// while the sketch runs.

// The time between check-ins. Without it: 3600.
#define TRACEGALE_INTERVAL_SECONDS(seconds) FUOTA_SETTING(set_interval_seconds(seconds), __COUNTER__)
// Where to show each step, such as Serial.
#define TRACEGALE_LOG(out) FUOTA_SETTING(set_log(out), __COUNTER__)
// What is sent: LOG_LEVEL_ERR, _WRN, _INF, _DBG or _NONE. Without it: LOG_LEVEL_INF.
#define TRACEGALE_LOG_LEVEL(level) FUOTA_SETTING(set_log_level(level), __COUNTER__)
// Must be the release's "Hardware" in the web app. Without it: "teensy41", or another for each flash layout.
#define TRACEGALE_HARDWARE(name) FUOTA_SETTING(set_hardware(name), __COUNTER__)
// TRACEGALE_HTTPS or TRACEGALE_MQTT, which it is without this. HTTPS passes more firewalls.
#define TRACEGALE_TRANSPORT(how) FUOTA_SETTING(set_transport(how), __COUNTER__)
// With false, the sketch calls FUOTA.confirm() itself.
#define TRACEGALE_CONFIRM_WHEN_ONLINE(yes) FUOTA_SETTING(set_confirm_when_online(yes), __COUNTER__)
// A function that is called all the time during a check-in. It must not use the modem.
#define TRACEGALE_WHILE_WAITING(function) FUOTA_SETTING(set_while_waiting(function), __COUNTER__)
// A function for when only a restart of the modem helps: it hangs, or an answer never came. It must return with the modem
// usable again. Without it, the library sends AT+CRESET. Needed if your modem has settings that a restart loses, such as
// a speed set with AT+IPR.
#define TRACEGALE_RESTART_MODEM(function) FUOTA_SETTING(set_restart_modem(function), __COUNTER__)

// Outside of functions it does its work before setup(). Not static, so that inside of one it does so each time.
#define FUOTA_SETTING(call, number) FUOTA_SETTING_NUMBER(call, number)
#define FUOTA_SETTING_NUMBER(call, number) [[maybe_unused]] const bool fuota_setting_##number = (FuotaTracegale::call, true)
