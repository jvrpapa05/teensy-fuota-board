/**
 * @file s76_mqtt.c
 * @brief MQTT over TLS through the SIM7600's own AT commands. See s76_mqtt.h.
 * @date 2026-11-16
 *
 * @copyright Copyright (c) 2026, PHITES Embedded Research and Development on
 *            Engineering
 */
#include "s76_mqtt.h"
#include "../fuota_http.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define LINE_MAX_LEN 96
#define CMD_TIMEOUT_MS 5000u
#define CERT_TIMEOUT_MS 10000u
#define START_TIMEOUT_MS 30000u
#define CLOSE_TIMEOUT_MS 10000u
#define STOP_URC_TIMEOUT_MS 2000u
#define STASH_PAUSE_MS 1000u /* within a block of data: none on a working modem */
#define LATE_OK_TIMEOUT_MS 1000u
/* One that works takes 5 s. The modem itself tries for 120 s or longer, and takes
 * no other connection meanwhile: see S76_DETAIL_STUCK. */
#define OPEN_TIMEOUT_MS 30000u
#define MQTT_REPLY_TIMEOUT_MS 30000u

static const char *const FILE_CA   = "tg_ca.der";
static const char *const FILE_CERT = "tg_cert.der";
static const char *const FILE_KEY  = "tg_key.der";

/* ------------------------------------------------------------------ I/O */
static uint32_t now(const struct s76_mqtt *m)
{
    return m->io.now_ms(m->io.ctx);
}

static uint32_t left(const struct s76_mqtt *m, uint32_t deadline)
{
    uint32_t t = now(m);
    return (int32_t)(deadline - t) > 0 ? deadline - t : 0;
}

static void trace(struct s76_mqtt *m, bool tx, const char *line)
{
    if (m->io.trace != NULL) {
        m->io.trace(m->io.ctx, tx, line);
    }
}

static void put(struct s76_mqtt *m, const void *data, size_t len)
{
    m->io.write(m->io.ctx, (const uint8_t *)data, len);
}

/* Sends one command line, ended by CR as the manual's examples are. */
static void cmd(struct s76_mqtt *m, const char *fmt, ...)
{
    char line[300];
    va_list ap;
    int n;

    va_start(ap, fmt);
    n = vsnprintf(line, sizeof line - 1, fmt, ap);
    va_end(ap);
    if (n < 0 || (size_t)n >= sizeof line - 1) {
        return; /* callers keep commands short; never send a cut one */
    }
    trace(m, true, line);
    line[n++] = '\r';
    put(m, line, (size_t)n);
}

static bool starts(const char *line, const char *prefix)
{
    return strncmp(line, prefix, strlen(prefix)) == 0;
}

static bool is_error(const char *line)
{
    return strcmp(line, "ERROR") == 0 || starts(line, "+CME ERROR");
}

/* Keeps len received bytes for mqtt_byte().
 *
 * A modem that restarts partway through them says RDY among them, where only its own
 * line ends it; seen on the bench. It is taken for one only after the bytes stopped
 * for a while, as they do while a modem starts: the data itself can hold the same
 * bytes, and does in an image of firmware built with this very file. */
static bool stash(struct s76_mqtt *m, size_t len, uint32_t deadline)
{
    static const char restarted[] = "\r\nRDY\r\n";
    size_t matched = 0;
    bool paused    = false; /* the bytes stopped for STASH_PAUSE_MS since the first */
    uint32_t last  = now(m);
    char note[40];

    snprintf(note, sizeof note, "(%u raw bytes)", (unsigned)len);
    trace(m, false, note);
    for (size_t i = 0; i < len; i++) {
        int c = m->io.read(m->io.ctx, left(m, deadline));
        if (c < 0 || m->rx_len == sizeof m->rx) {
            m->connected = false; /* bytes are missing: the stream is useless now */
            return false;
        }
        m->rx[(m->rx_pos + m->rx_len++) % sizeof m->rx] = (uint8_t)c;
        uint32_t t = now(m);
        if (i > 0 && t - last >= STASH_PAUSE_MS) {
            paused = true;
        }
        last    = t;
        matched = c == restarted[matched] ? matched + 1 : c == restarted[0] ? 1 : 0;
        if (matched == sizeof restarted - 1 && paused) {
            trace(m, false, "RDY, among the raw bytes");
            m->connected       = false;
            m->modem_restarted = true;
            return false;
        }
    }
    return true;
}

#define LINE_NONE (-1)
#define LINE_PROMPT (-2)

/*
 * Reads one non-empty line, without its CR LF. Data from the server, which can
 * come between any two lines, is taken out here and kept for mqtt_byte().
 * @return its length, LINE_NONE, or LINE_PROMPT for a '>' if prompt is set.
 * With once set, also LINE_NONE after data, so the caller can look at it.
 */
static int next_line(struct s76_mqtt *m, char *buf, size_t cap, uint32_t deadline, bool prompt, bool once)
{
    size_t n = 0;

    for (;;) {
        int c = m->io.read(m->io.ctx, left(m, deadline));
        if (c < 0) {
            return LINE_NONE;
        }
        if (c == '>' && n == 0 && prompt) {
            return LINE_PROMPT;
        }
        if (c == '\r') {
            continue;
        }
        if (c != '\n') {
            if (n < cap - 1) {
                buf[n++] = (char)c;
            }
            continue;
        }
        if (n == 0) {
            continue; /* blank line between responses */
        }
        buf[n] = '\0';
        n      = 0;
        trace(m, false, buf);
        if (starts(buf, "+CCHRECV:")) {
            const char *v = strstr(buf, "DATA,0,"); /* else the end of a read: no data */
            if (v != NULL && (!stash(m, (size_t)strtoul(v + 7, NULL, 10), deadline) || once)) {
                return LINE_NONE;
            }
            continue;
        }
        if (starts(buf, "+CCH_PEER_CLOSED:") || starts(buf, "+CCH_RECV_CLOSED:") || starts(buf, "+CCHCLOSE:")) {
            m->connected = false;
        }
        if (strcmp(buf, "RDY") == 0) { /* the modem restarted by itself: nothing more will come */
            m->connected       = false;
            m->modem_restarted = true;
        }
        return (int)strlen(buf);
    }
}

static int read_line(struct s76_mqtt *m, char *buf, size_t cap, uint32_t deadline)
{
    return next_line(m, buf, cap, deadline, false, false);
}

/* Waits for OK. @return S76_OK, S76_ERR_AT or S76_ERR_NO_REPLY. */
static enum s76_result wait_ok(struct s76_mqtt *m, uint32_t timeout_ms)
{
    uint32_t deadline = now(m) + timeout_ms;
    char line[LINE_MAX_LEN];

    while (read_line(m, line, sizeof line, deadline) >= 0) {
        if (strcmp(line, "OK") == 0) {
            return S76_OK;
        }
        if (is_error(line)) {
            return S76_ERR_AT;
        }
    }
    return S76_ERR_NO_REPLY;
}

/*
 * Waits for an asynchronous result "<prefix> <index>,<err>" or "<prefix> <err>",
 * which the modem sends after OK, or before ERROR. Some firmware (LE20B04SIM7600G)
 * sends some of them before OK; then this waits for that too. Otherwise the OK would
 * be taken for the next command's, and the one after it sent too early and lost.
 * @return the err value (0 is success), or -1 on ERROR without one, -2 on no reply.
 */
static int wait_result(struct s76_mqtt *m, const char *prefix, bool indexed, uint32_t timeout_ms)
{
    uint32_t deadline = now(m) + timeout_ms;
    char line[LINE_MAX_LEN];
    bool ok = false;

    while (read_line(m, line, sizeof line, deadline) >= 0) {
        if (strcmp(line, "OK") == 0) {
            ok = true;
        }
        if (starts(line, prefix)) {
            const char *v = line + strlen(prefix);
            if (indexed) {
                v = strchr(v, ',');
            }
            int err = v == NULL ? -1 : atoi(indexed ? v + 1 : v);
            if (!ok) {
                (void)wait_ok(m, LATE_OK_TIMEOUT_MS);
            }
            return err;
        }
        if (is_error(line)) {
            return -1;
        }
    }
    return -2;
}

/* After a command that prompts with '>', waits for the prompt. */
static enum s76_result wait_prompt(struct s76_mqtt *m, uint32_t timeout_ms)
{
    uint32_t deadline = now(m) + timeout_ms;
    char line[LINE_MAX_LEN];
    int n;

    while ((n = next_line(m, line, sizeof line, deadline, true, false)) != LINE_NONE) {
        if (n == LINE_PROMPT) {
            return S76_OK;
        }
        if (is_error(line)) {
            return S76_ERR_AT;
        }
    }
    return S76_ERR_NO_REPLY;
}

/* "<command>" then '>' then exactly len bytes of data. */
static enum s76_result send_with_prompt(struct s76_mqtt *m, const uint8_t *data, size_t len)
{
    enum s76_result r = wait_prompt(m, CMD_TIMEOUT_MS);
    if (r == S76_OK) {
        char note[40];
        snprintf(note, sizeof note, "> (%u bytes)", (unsigned)len);
        trace(m, true, note);
        put(m, data, len);
    } else {
        trace(m, false, r == S76_ERR_AT ? "(ERROR instead of >)" : "(no > prompt)");
    }
    return r;
}

static enum s76_result simple(struct s76_mqtt *m, const char *fmt, const char *arg, int n1)
{
    if (arg != NULL) {
        cmd(m, fmt, arg);
    } else {
        cmd(m, fmt, n1);
    }
    return wait_ok(m, CMD_TIMEOUT_MS);
}

/* ------------------------------------------------------------ open steps */
static enum s76_result attention(struct s76_mqtt *m)
{
    for (int i = 0; i < 3; i++) {
        cmd(m, "AT");
        if (wait_ok(m, 1000) == S76_OK) {
            cmd(m, "ATE0"); /* no echo: replies are easier to parse */
            return wait_ok(m, CMD_TIMEOUT_MS);
        }
    }
    return S76_ERR_NO_REPLY;
}

/* AT+CGREG? until registered (stat 1, home, or 5, roaming). */
static enum s76_result registered(struct s76_mqtt *m, uint32_t timeout_ms)
{
    uint32_t deadline = now(m) + timeout_ms;

    for (;;) {
        char line[LINE_MAX_LEN];
        int stat = -1;

        cmd(m, "AT+CGREG?");
        uint32_t step = now(m) + CMD_TIMEOUT_MS;
        while (read_line(m, line, sizeof line, step) >= 0) {
            if (starts(line, "+CGREG:")) {
                const char *v = strchr(line, ',');
                stat = v != NULL ? atoi(v + 1) : -1;
            } else if (strcmp(line, "OK") == 0 || is_error(line)) {
                break;
            }
        }
        if (stat == 1 || stat == 5) {
            return S76_OK;
        }
        m->detail = stat;
        if (left(m, deadline) == 0) {
            return S76_ERR_NOT_REGISTERED;
        }
        /* about a second between polls; any stray bytes are consumed */
        uint32_t wait = left(m, deadline) < 1000 ? left(m, deadline) : 1000;
        (void)m->io.read(m->io.ctx, wait);
    }
}

static enum s76_result upload(struct s76_mqtt *m, const char *name, const uint8_t *der, size_t len)
{
    enum s76_result r;

    if (der == NULL || len == 0 || len > S76_CERT_MAX) {
        return S76_ERR_CERT;
    }
    cmd(m, "AT+CCERTDOWN=\"%s\",%u", name, (unsigned)len);
    r = send_with_prompt(m, der, len);
    if (r == S76_OK) {
        r = wait_ok(m, CERT_TIMEOUT_MS);
    }
    return r == S76_OK ? S76_OK : S76_ERR_CERT;
}

/* SSL context 1: telemetry has 0, with other settings.
 * Tracegale's binding: TLS 1.2 or later, always verify the server, the
 * device's own certificate, SNI. Certificate expiry is not checked
 * ("ignorelocaltime" 1, set here because any modem may be fitted): this board
 * has no clock to give it with AT+CCLK. Signatures are still verified. */
static enum s76_result tls_config(struct s76_mqtt *m)
{
    static const char *const fmts[] = {
        "AT+CSSLCFG=\"sslversion\",1,3", "AT+CSSLCFG=\"authmode\",1,2", "AT+CSSLCFG=\"enableSNI\",1,1",
    };
    for (size_t i = 0; i < sizeof fmts / sizeof fmts[0]; i++) {
        cmd(m, fmts[i]);
        if (wait_ok(m, CMD_TIMEOUT_MS) != S76_OK) {
            return S76_ERR_TLS;
        }
    }
    cmd(m, "AT+CSSLCFG=\"ignorelocaltime\",1,1");
    (void)wait_ok(m, CMD_TIMEOUT_MS); /* already the default */
    if (simple(m, "AT+CSSLCFG=\"cacert\",1,\"%s\"", FILE_CA, 0) != S76_OK ||
        simple(m, "AT+CSSLCFG=\"clientcert\",1,\"%s\"", FILE_CERT, 0) != S76_OK ||
        simple(m, "AT+CSSLCFG=\"clientkey\",1,\"%s\"", FILE_KEY, 0) != S76_OK) {
        return S76_ERR_TLS;
    }
    return S76_OK;
}

/* Only characters a host name or IPv4 address can have: the value goes inside
 * a quoted AT parameter, so a quote or a control character must never pass. */
static bool host_ok(const char *host)
{
    size_t n = strlen(host);
    if (n == 0 || n > 200) {
        return false;
    }
    for (size_t i = 0; i < n; i++) {
        char c = host[i];
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '.' || c == '-')) {
            return false;
        }
    }
    return true;
}

static bool identity_ok(const char *id)
{
    size_t n = strlen(id);
    if (n == 0 || n > S76_IDENTITY_MAX) {
        return false;
    }
    for (size_t i = 0; i < n; i++) {
        char c = id[i];
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-' || c == '_')) {
            return false;
        }
    }
    return true;
}

/* ------------------------------------------------------------------ MQTT */
#define MQTT_CONNACK 0x20
#define MQTT_PUBLISH 0x30
#define MQTT_SUBACK 0x90

/* Sends what is waiting in m->tx through the TLS connection. */
static enum s76_result flush(struct s76_mqtt *m)
{
    enum s76_result r;

    if (m->tx_len == 0) {
        return S76_OK;
    }
    cmd(m, "AT+CCHSEND=0,%u", (unsigned)m->tx_len);
    r         = send_with_prompt(m, m->tx, m->tx_len);
    m->tx_len = 0;
    if (r == S76_OK) {
        r = wait_ok(m, CMD_TIMEOUT_MS);
    }
    if (r != S76_OK) {
        return m->connected ? S76_ERR_SEND : S76_ERR_CONN_LOST;
    }
    return S76_OK;
}

static enum s76_result send_bytes(struct s76_mqtt *m, const void *data, size_t len)
{
    const uint8_t *p = data;
    enum s76_result r = S76_OK;

    while (len > 0 && r == S76_OK) {
        size_t n = sizeof m->tx - m->tx_len;
        n        = len < n ? len : n;
        memcpy(&m->tx[m->tx_len], p, n);
        m->tx_len += n;
        p += n;
        len -= n;
        if (m->tx_len == sizeof m->tx) {
            r = flush(m);
        }
    }
    return r;
}

static enum s76_result send_u16(struct s76_mqtt *m, size_t v)
{
    const uint8_t b[2] = {(uint8_t)(v >> 8), (uint8_t)v};
    return send_bytes(m, b, 2);
}

static enum s76_result send_string(struct s76_mqtt *m, const char *s)
{
    enum s76_result r = send_u16(m, strlen(s));
    return r == S76_OK ? send_bytes(m, s, strlen(s)) : r;
}

static enum s76_result send_header(struct s76_mqtt *m, uint8_t first, size_t remaining)
{
    uint8_t b[5];
    size_t n = 0;

    b[n++] = first;
    do {
        b[n] = remaining & 0x7F;
        remaining >>= 7;
        b[n] |= remaining > 0 ? 0x80 : 0;
        n++;
    } while (remaining > 0);
    return send_bytes(m, b, n);
}

/* The next byte from the server, or -1. */
static int mqtt_byte(struct s76_mqtt *m, uint32_t deadline)
{
    char line[LINE_MAX_LEN];

    while (m->rx_len == 0) {
        if (!m->connected || left(m, deadline) == 0) {
            return -1;
        }
        (void)next_line(m, line, sizeof line, deadline, false, true);
    }
    uint8_t b = m->rx[m->rx_pos];
    m->rx_pos = (m->rx_pos + 1) % sizeof m->rx;
    m->rx_len--;
    return b;
}

/* Reads len bytes, keeping the first cap of them. */
static bool mqtt_bytes(struct s76_mqtt *m, uint8_t *buf, size_t cap, size_t len, uint32_t deadline)
{
    for (size_t i = 0; i < len; i++) {
        int c = mqtt_byte(m, deadline);
        if (c < 0) {
            return false;
        }
        if (i < cap) {
            buf[i] = (uint8_t)c;
        }
    }
    return true;
}

static bool mqtt_header(struct s76_mqtt *m, uint8_t *first, size_t *remaining, uint32_t deadline)
{
    int c = mqtt_byte(m, deadline);

    *first     = (uint8_t)c;
    *remaining = 0;
    for (int shift = 0; c >= 0 && shift < 28; shift += 7) {
        c = mqtt_byte(m, deadline);
        if (c >= 0) {
            *remaining |= (size_t)(c & 0x7F) << shift;
            if ((c & 0x80) == 0) {
                return true;
            }
        }
    }
    return false;
}

static enum s76_result nothing_came(const struct s76_mqtt *m)
{
    return m->connected ? S76_ERR_TIMEOUT : S76_ERR_CONN_LOST;
}

/* Waits for CONNACK or SUBACK, whose last byte is the result. */
static enum s76_result wait_ack(struct s76_mqtt *m, uint8_t type, size_t len, uint8_t *result)
{
    uint32_t deadline = now(m) + MQTT_REPLY_TIMEOUT_MS;
    uint8_t first, b[3];
    size_t remaining;

    if (!mqtt_header(m, &first, &remaining, deadline)) {
        return nothing_came(m);
    }
    if (first != type || remaining != len) {
        return S76_ERR_BAD_REPLY;
    }
    if (!mqtt_bytes(m, b, sizeof b, len, deadline)) {
        return nothing_came(m);
    }
    *result = b[len - 1];
    return S76_OK;
}

static enum s76_result mqtt_connect(struct s76_mqtt *m, const struct s76_config *cfg)
{
    static const uint8_t v311[] = {0, 4, 'M', 'Q', 'T', 'T', 4, 0x02 /* clean session */};
    uint8_t code                = 0;
    enum s76_result r;

    if ((r = send_header(m, 0x10, sizeof v311 + 2 + 2 + strlen(cfg->identity))) != S76_OK ||
        (r = send_bytes(m, v311, sizeof v311)) != S76_OK || (r = send_u16(m, cfg->keepalive_s)) != S76_OK ||
        (r = send_string(m, cfg->identity)) != S76_OK || (r = flush(m)) != S76_OK ||
        (r = wait_ack(m, MQTT_CONNACK, 2, &code)) != S76_OK) {
        return r;
    }
    if (code != 0) {
        m->detail = code;
        return S76_ERR_REFUSED;
    }

    const uint8_t qos = 1;
    if ((r = send_header(m, 0x82, 2 + 2 + strlen(m->down) + 1)) != S76_OK || (r = send_u16(m, 1)) != S76_OK ||
        (r = send_string(m, m->down)) != S76_OK || (r = send_bytes(m, &qos, 1)) != S76_OK ||
        (r = flush(m)) != S76_OK || (r = wait_ack(m, MQTT_SUBACK, 3, &code)) != S76_OK) {
        return r;
    }
    if (code > 2) {
        m->detail = code;
        return S76_ERR_CONNECT;
    }
    return S76_OK;
}

/* Starts the modem's TLS service. One left over from before a restart of this
 * board refuses to start again, so it is stopped first. */
static enum s76_result tls_start(struct s76_mqtt *m)
{
    int err = -1;

    for (int i = 0; i < 2 && err != 0; i++) {
        if (i > 0) {
            cmd(m, "AT+CCHCLOSE=0");
            (void)wait_ok(m, CMD_TIMEOUT_MS);
            cmd(m, "AT+CCHSTOP");
            (void)wait_result(m, "+CCHSTOP:", false, CMD_TIMEOUT_MS);
        }
        cmd(m, "AT+CCHSET=0,0"); /* received data comes by itself: the default */
        (void)wait_ok(m, CMD_TIMEOUT_MS);
        cmd(m, "AT+CCHSTART");
        err = wait_result(m, "+CCHSTART:", false, START_TIMEOUT_MS);
    }
    /* Seen on hardware: refused both times, because it still ran, and opening
     * a connection then worked. So a refusal (-1) is left for that to judge. */
    m->detail = err > 0 ? err : 0;
    return err == 0 || err == -1 ? S76_OK : S76_ERR_CONNECT;
}

/* The modem's TLS connection, with the settings of context 1. They are cleared
 * by every close, hence set again here. */
static enum s76_result tls_connect(struct s76_mqtt *m, const struct s76_config *cfg)
{
    cmd(m, "AT+CCHSSLCFG=0,1");
    if (wait_ok(m, CMD_TIMEOUT_MS) != S76_OK) {
        return S76_ERR_TLS;
    }
    m->connected = true; /* until a line says otherwise */
    cmd(m, "AT+CCHOPEN=0,\"%s\",%u,2,%u", cfg->host, (unsigned)cfg->port, (unsigned)cfg->local_port);
    int err = wait_result(m, "+CCHOPEN:", true, OPEN_TIMEOUT_MS);

    if (err == 0) {
        return m->connected ? S76_OK : S76_ERR_CONN_LOST;
    }
    m->connected = false;
    m->detail    = err < 0 ? S76_DETAIL_STUCK : err;
    switch (err) {
    case -2: /* not a word */
    case 5:
        return S76_ERR_TIMEOUT;
    case 13:
        return S76_ERR_DNS;
    case 15:
    case 19:
        return S76_ERR_TLS;
    default:
        return S76_ERR_CONNECT;
    }
}

/* ------------------------------------------------------------------- API */
void s76_mqtt_init(struct s76_mqtt *m, const struct s76_io *io)
{
    memset(m, 0, sizeof *m);
    m->io = *io;
}

enum s76_result s76_mqtt_open(struct s76_mqtt *m, const struct s76_config *cfg)
{
    enum s76_result r;

    m->connected       = false;
    m->modem_restarted = false;
    m->detail          = 0;
    m->rx_len = m->tx_len = 0;
    m->packet_id          = 1;
    m->http               = cfg->http;
    m->http_host          = cfg->host;
    m->http_port          = cfg->port;
    m->http_status        = 0;

    if (!host_ok(cfg->host) || cfg->port == 0 || cfg->local_port == 0 || !identity_ok(cfg->identity) || cfg->keepalive_s == 0) {
        return S76_ERR_CONNECT;
    }
    snprintf(m->up, sizeof m->up, "tg/v1/%s/up", cfg->identity);
    snprintf(m->down, sizeof m->down, "tg/v1/%s/down", cfg->identity);

    if ((r = attention(m)) != S76_OK) {
        return r;
    }
    if ((r = registered(m, cfg->register_timeout_ms)) != S76_OK) {
        return r;
    }
    if (!cfg->stored && ((r = upload(m, FILE_CA, cfg->ca, cfg->ca_len)) != S76_OK ||
                         (r = upload(m, FILE_CERT, cfg->cert, cfg->cert_len)) != S76_OK ||
                         (r = upload(m, FILE_KEY, cfg->key, cfg->key_len)) != S76_OK)) {
        return r;
    }
    if ((r = tls_config(m)) != S76_OK) {
        return r;
    }

    if ((r = tls_start(m)) != S76_OK || (r = tls_connect(m, cfg)) != S76_OK ||
        (!cfg->http && (r = mqtt_connect(m, cfg)) != S76_OK)) {
        m->connected = false;
        return r;
    }
    return S76_OK;
}

enum s76_result s76_mqtt_send(struct s76_mqtt *m, const uint8_t *tx, size_t tx_len)
{
    enum s76_result r;

    m->detail = 0;
    if (!m->connected) {
        return S76_ERR_CONN_LOST;
    }
    if (tx_len == 0 || tx_len > S76_PAYLOAD_MAX) {
        return S76_ERR_TOO_LARGE;
    }

    if (m->http) {
        char head[FUOTA_HTTP_HEAD_MAX];
        size_t len = fuota_http_head(head, sizeof head, m->http_host, m->http_port, tx_len);

        if (len == 0) {
            return S76_ERR_CONNECT;
        }
        if ((r = send_bytes(m, head, len)) != S76_OK || (r = send_bytes(m, tx, tx_len)) != S76_OK) {
            return r;
        }
        return flush(m);
    }

    m->packet_id = m->packet_id == 0xFFFF ? 1 : m->packet_id + 1;
    if ((r = send_header(m, MQTT_PUBLISH | 0x02 /* QoS 1 */, 2 + strlen(m->up) + 2 + tx_len)) != S76_OK ||
        (r = send_string(m, m->up)) != S76_OK || (r = send_u16(m, m->packet_id)) != S76_OK ||
        (r = send_bytes(m, tx, tx_len)) != S76_OK) {
        return r;
    }
    return flush(m);
}

struct http_source {
    struct s76_mqtt *m;
    uint32_t deadline;
};

static int http_next(void *context)
{
    struct http_source *s = context;
    return mqtt_byte(s->m, s->deadline);
}

static enum s76_result http_receive(struct s76_mqtt *m, uint8_t *rx, size_t rx_cap, size_t *rx_len, uint32_t deadline)
{
    struct http_source source = {m, deadline};
    int got = fuota_http_answer(http_next, &source, rx, rx_cap, rx_len);

    if (got == 200) {
        return S76_OK;
    }
    *rx_len = 0;
    if (got == FUOTA_HTTP_NOTHING) {
        return nothing_came(m);
    }
    m->http_status = got > 0 ? got : 0;
    return got == FUOTA_HTTP_TOO_LARGE ? S76_ERR_TOO_LARGE : S76_ERR_BAD_REPLY;
}

enum s76_result s76_mqtt_receive(struct s76_mqtt *m, uint8_t *rx, size_t rx_cap, size_t *rx_len, uint32_t timeout_ms)
{
    uint32_t deadline = now(m) + timeout_ms;
    enum s76_result r;

    *rx_len   = 0;
    m->detail = 0;
    if (m->http) {
        return http_receive(m, rx, rx_cap, rx_len, deadline);
    }

    /* The acknowledgement and the reply can come in either order, and only the
     * reply matters: the server answers every message it got. */
    for (;;) {
        char topic[S76_TOPIC_MAX + 1];
        uint8_t first, b[2], id[2];
        size_t remaining;

        if (!mqtt_header(m, &first, &remaining, deadline)) {
            return nothing_came(m);
        }
        if ((first & 0xF0) != MQTT_PUBLISH) {
            if (!mqtt_bytes(m, NULL, 0, remaining, deadline)) {
                return nothing_came(m);
            }
            continue;
        }

        size_t qos = (first >> 1) & 3, head = qos > 0 ? 4 : 2;
        if (!mqtt_bytes(m, b, 2, 2, deadline)) {
            return nothing_came(m);
        }
        size_t topic_len = (size_t)b[0] << 8 | b[1];
        if (head + topic_len > remaining) {
            return S76_ERR_BAD_REPLY;
        }
        size_t payload = remaining - head - topic_len;
        if (!mqtt_bytes(m, (uint8_t *)topic, S76_TOPIC_MAX, topic_len, deadline) ||
            (qos > 0 && !mqtt_bytes(m, id, 2, 2, deadline))) {
            return nothing_came(m);
        }
        topic[topic_len < S76_TOPIC_MAX ? topic_len : S76_TOPIC_MAX] = '\0';
        bool ours = strcmp(topic, m->down) == 0;
        if (!mqtt_bytes(m, rx, ours ? rx_cap : 0, payload, deadline)) {
            return nothing_came(m);
        }
        if (qos > 0 && ((r = send_header(m, 0x40, 2)) != S76_OK || (r = send_bytes(m, id, 2)) != S76_OK ||
                        (r = flush(m)) != S76_OK)) {
            return r;
        }
        if (ours) {
            if (payload > rx_cap) {
                return S76_ERR_TOO_LARGE;
            }
            *rx_len = payload;
            return S76_OK;
        }
    }
}

enum s76_result s76_mqtt_exchange(struct s76_mqtt *m, const uint8_t *tx, size_t tx_len, uint8_t *rx, size_t rx_cap,
                                  size_t *rx_len, uint32_t timeout_ms)
{
    enum s76_result r = s76_mqtt_send(m, tx, tx_len);

    *rx_len = 0;
    return r == S76_OK ? s76_mqtt_receive(m, rx, rx_cap, rx_len, timeout_ms) : r;
}

enum s76_result s76_mqtt_delete_credentials(struct s76_mqtt *m)
{
    const char *const names[] = {FILE_CA, FILE_CERT, FILE_KEY};
    enum s76_result r = attention(m);

    if (r != S76_OK) {
        return r;
    }
    for (size_t i = 0; i < 3; i++) {
        /* Quoted, as the module's other file commands take it. The manual's
         * syntax line shows no quotes and no example: CONFIRM ON THE MODEM. */
        cmd(m, "AT+CCERTDELE=\"%s\"", names[i]);
        if (wait_ok(m, CMD_TIMEOUT_MS) == S76_ERR_NO_REPLY) {
            r = S76_ERR_NO_REPLY; /* ERROR only means the file was not there */
        }
    }
    return r;
}

void s76_mqtt_close(struct s76_mqtt *m)
{
    static const uint8_t disconnect[] = {0xE0, 0};

    if (m->connected && !m->http) {
        m->tx_len = 0;
        if (send_bytes(m, disconnect, sizeof disconnect) == S76_OK) {
            (void)flush(m);
        }
    }
    cmd(m, "AT+CCHCLOSE=0");
    (void)wait_result(m, "+CCHCLOSE:", true, CLOSE_TIMEOUT_MS);
    (void)wait_ok(m, 200); /* the OK may come after it */
    /* Only briefly: on hardware the result did not always follow the OK. */
    cmd(m, "AT+CCHSTOP");
    (void)wait_result(m, "+CCHSTOP:", false, STOP_URC_TIMEOUT_MS);
    (void)wait_ok(m, 200);
    m->connected = false;
}
