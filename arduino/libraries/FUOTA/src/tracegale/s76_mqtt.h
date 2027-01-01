/**
 * @file s76_mqtt.h
 * @brief MQTT over the SIM7600's own TLS connection, in portable C.
 *
 * @copyright Copyright (c) 2026, PHITES Embedded Research and Development on
 *            Engineering
 *
 * Started from the hardware_accelerator repo's driver. No Zephyr here on
 * purpose: the same code runs on the board (modem_mqtt.c gives it the UART) and
 * on a PC against a simulated SIM7600 (tests/sim7600/).
 *
 * WHAT IT CARRIES is Tracegale's MQTT binding: MQTT 3.1.1 over TLS 1.2 or later,
 * the server always verified, the device authenticated by its certificate, a
 * clean session with the identity as client ID, publish to tg/v1/<identity>/up
 * and subscribe to tg/v1/<identity>/down at QoS 1, one message outstanding.
 *
 * THE MODEM ONLY DOES TLS; MQTT is spoken here. Its own MQTT commands
 * (AT+CMQTT...) work on the nRF board, but on this one (SIM7600M22_V2.0.1) they
 * never connected with TLS, to three different brokers, while a plain TLS
 * connection to the same server did (2026-12-15).
 *
 * A CONNECTION CAN HANG. When the mobile network swallows it, the modem keeps
 * trying for two to five minutes, and refuses to close, stop or open another.
 * Only restarting the modem ends that sooner; s76_mqtt_open() then fails with
 * detail S76_DETAIL_STUCK, and the caller restarts it.
 *
 * From SIMCom's "SIM7500_SIM7600 Series AT Command Manual V3.00", chapter 10:
 *   AT+CCERTDOWN           upload the CA, certificate and key, as .der files
 *   AT+CSSLCFG             context 1: TLS 1.2, server and client verified, SNI
 *   AT+CCHSTART/CCHSSLCFG/CCHOPEN   the connection
 *   AT+CCHSEND             then '>' and the bytes
 *   +CCHRECV: DATA,0,<n>   then n bytes, whenever they arrive
 */
#ifndef S76_MQTT_H
#define S76_MQTT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Results. Kept separate from Tracegale's enum so this file has no Zephyr or
 * Tracegale dependency; tracegale_link.c maps them. */
enum s76_result {
    S76_OK = 0,
    S76_ERR_NO_REPLY,      /* the modem did not answer an AT command */
    S76_ERR_AT,            /* the modem answered ERROR */
    S76_ERR_NOT_REGISTERED,/* no network registration */
    S76_ERR_CERT,          /* a credential could not be uploaded */
    S76_ERR_DNS,
    S76_ERR_TLS,
    S76_ERR_REFUSED,       /* by the broker; detail = CONNACK code 1..5 */
    S76_ERR_CONNECT,       /* any other connect or subscribe failure */
    S76_ERR_SEND,          /* the modem did not take the data */
    S76_ERR_TIMEOUT,       /* no reply message in time */
    S76_ERR_CONN_LOST,     /* closed by the other side */
    S76_ERR_TOO_LARGE,     /* the reply does not fit, or a value exceeds the modem's limits */
    S76_ERR_BAD_REPLY,     /* not MQTT, or not what was expected */
};

/* The UART and a clock. read() returns the next byte, or -1 when none arrives
 * within timeout_ms. */
struct s76_io {
    void *ctx;
    void (*write)(void *ctx, const uint8_t *data, size_t len);
    int (*read)(void *ctx, uint32_t timeout_ms);
    uint32_t (*now_ms)(void *ctx);
    /* Optional, may be NULL: each AT command line sent (tx true) and each
     * response line received, for debugging. Payload bytes are never passed. */
    void (*trace)(void *ctx, bool tx, const char *line);
};

/* Everything open() needs. Pointers must stay valid until open() returns. */
struct s76_config {
    const char *host;
    uint16_t port;
    uint16_t local_port;                /* a new one every time, so none is still in use */
    const char *identity;               /* certificate CN: client ID and topics */
    const uint8_t *ca, *cert, *key;     /* DER */
    size_t ca_len, cert_len, key_len;
    bool stored;                        /* this modem already holds these three: no upload */
    bool http;                          /* Tracegale's HTTPS binding in place of MQTT; no topics, no client ID */
    uint16_t keepalive_s;               /* 1..64800 */
    uint32_t register_timeout_ms;       /* how long to wait for the network */
};

#define S76_IDENTITY_MAX 39       /* "enroll-" + 32 hex digits, Tracegale's TG_IDENTITY_MAX */
#define S76_TOPIC_MAX 64          /* "tg/v1/" + identity (<= 39) + "/down" */
#define S76_DETAIL_STUCK (-2) /* still busy with a connection: restart the modem */
#define S76_PAYLOAD_MAX 10240     /* the most in one message */
#define S76_CERT_MAX 10240        /* AT+CCERTDOWN limit */

struct s76_mqtt {
    struct s76_io io;
    char up[S76_TOPIC_MAX];
    char down[S76_TOPIC_MAX];
    bool connected;
    bool http;                          /* as in the config */
    const char *http_host;
    uint16_t http_port;
    int http_status;                    /* what an HTTP server answered in place of a message, such as 502 */
    bool modem_restarted; /* it said RDY: it restarted, and the connection is gone */
    uint16_t packet_id;
    uint8_t tx[1024];   /* gathered, so a small message is one AT+CCHSEND */
    size_t tx_len;
    uint8_t rx[6144];   /* received and not read yet, from rx_pos */
    size_t rx_pos, rx_len;
    int detail; /* modem error code behind the last failure, or CONNACK code */
};

void s76_mqtt_init(struct s76_mqtt *m, const struct s76_io *io);

/* Uploads the credentials, configures TLS, connects and subscribes. */
enum s76_result s76_mqtt_open(struct s76_mqtt *m, const struct s76_config *cfg);

/* Publishes tx on the up topic and waits up to timeout_ms for the next message
 * on the down topic, which is copied into rx. */
enum s76_result s76_mqtt_exchange(struct s76_mqtt *m, const uint8_t *tx, size_t tx_len, uint8_t *rx, size_t rx_cap,
                                  size_t *rx_len, uint32_t timeout_ms);

/* The two halves of that, for having several messages on their way at once. The
 * replies not received yet must fit in s76_mqtt.rx. */
enum s76_result s76_mqtt_send(struct s76_mqtt *m, const uint8_t *tx, size_t tx_len);
enum s76_result s76_mqtt_receive(struct s76_mqtt *m, uint8_t *rx, size_t rx_cap, size_t *rx_len, uint32_t timeout_ms);

/* Disconnects and stops the service. Always safe to call. */
void s76_mqtt_close(struct s76_mqtt *m);

/* Deletes the three credential files from the modem (AT+CCERTDELE), for when
 * Tracegale's credentials are erased. @return S76_OK if the modem confirmed
 * all three, or found none to delete. */
enum s76_result s76_mqtt_delete_credentials(struct s76_mqtt *m);

#ifdef __cplusplus
}
#endif

#endif /* S76_MQTT_H */
