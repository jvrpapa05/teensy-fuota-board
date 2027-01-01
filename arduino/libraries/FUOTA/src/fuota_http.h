/* Copyright (c) 2026 PHITES, https://innotech.ph. SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0 */
/* Tracegale's messages over HTTP/1.1, inside of a TLS connection that somebody else has opened: for each message a POST, whose
 * answer has the reply. See "HTTPS" in the specification of its protocol. */
#ifndef FUOTA_HTTP_H
#define FUOTA_HTTP_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define FUOTA_HTTP_HEAD_MAX 320 /* a server's name has up to 127 characters */

/* Writes what goes before a message of this length, and returns its own length. 0 if it does not fit. */
size_t fuota_http_head(char *out, size_t size, const char *host, uint16_t port, size_t length);

enum {
	FUOTA_HTTP_NOTHING = -1, /* next() had no more */
	FUOTA_HTTP_NOT_HTTP = -2,
	FUOTA_HTTP_TOO_LARGE = -3,
};

/* Reads a whole answer. next() gives its bytes one by one, or -1 if none comes any more. Returns the status, such as 200, with
 * what the answer carries in body, or one of the above. */
int fuota_http_answer(int (*next)(void *context), void *context, uint8_t *body, size_t size, size_t *length);

#ifdef __cplusplus
}
#endif
#endif
