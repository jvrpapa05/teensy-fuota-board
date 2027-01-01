/* Copyright (c) 2026 PHITES, https://innotech.ph. SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0 */
#include "fuota_http.h"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define LINES_MAX 100 /* in the head of an answer: no end of them would mean that it is no HTTP server */

size_t fuota_http_head(char *out, size_t size, const char *host, uint16_t port, size_t length)
{
	char number[8] = "";

	if (port != 443)
		snprintf(number, sizeof(number), ":%u", (unsigned)port);
	int n = snprintf(out, size,
			 "POST /v1/m HTTP/1.1\r\n"
			 "Host: %s%s\r\n"
			 "Content-Type: application/vnd.tracegale+cbor\r\n"
			 "Content-Length: %u\r\n\r\n", host, number, (unsigned)length);
	return n > 0 && (size_t)n < size ? (size_t)n : 0;
}

struct reader {
	int (*next)(void *context);
	void *context;
	uint8_t *body;
	size_t size, length;
};

/* A line without its end, in small letters. What does not fit is left out. 0, or FUOTA_HTTP_NOTHING. */
static int read_line(struct reader *r, char *line, size_t size)
{
	size_t n = 0;

	for (;;) {
		int c = r->next(r->context);

		if (c < 0)
			return FUOTA_HTTP_NOTHING;
		if (c == '\n') {
			line[n > 0 && line[n - 1] == '\r' ? n - 1 : n] = 0;
			return 0;
		}
		if (n + 1 < size)
			line[n++] = c >= 'A' && c <= 'Z' ? c + 32 : c;
	}
}

/* A number at the start of text, up to 9 digits. -1 if there is none. */
static long number(const char *text, unsigned base)
{
	long n = 0;
	int digits = 0;

	while (*text == ' ' || *text == '\t')
		text++;
	for (;; text++, digits++) {
		unsigned v = *text >= '0' && *text <= '9' ? (unsigned)(*text - '0')
			     : *text >= 'a' && *text <= 'f' ? (unsigned)(*text - 'a' + 10) : 99;

		if (v >= base)
			break;
		if (digits == (base == 16 ? 7 : 9))
			return -1;
		n = n * base + v;
	}
	return digits ? n : -1;
}

/* Keeps what fits, and reads over the rest, so that the next answer begins where it should. */
static int read_bytes(struct reader *r, size_t count)
{
	while (count--) {
		int c = r->next(r->context);

		if (c < 0)
			return FUOTA_HTTP_NOTHING;
		if (r->length < r->size)
			r->body[r->length] = (uint8_t)c;
		r->length++;
	}
	return 0;
}

static int read_chunks(struct reader *r)
{
	char line[40];

	for (;;) {
		long count;

		if (read_line(r, line, sizeof(line)))
			return FUOTA_HTTP_NOTHING;
		count = number(line, 16);
		if (count < 0)
			return FUOTA_HTTP_NOT_HTTP;
		if (count == 0)
			break;
		if (read_bytes(r, (size_t)count) || read_line(r, line, sizeof(line)))
			return FUOTA_HTTP_NOTHING;
		if (line[0])
			return FUOTA_HTTP_NOT_HTTP;
	}
	for (int i = 0; i < LINES_MAX; i++) { /* headers may follow here too */
		if (read_line(r, line, sizeof(line)))
			return FUOTA_HTTP_NOTHING;
		if (!line[0])
			return 0;
	}
	return FUOTA_HTTP_NOT_HTTP;
}

int fuota_http_answer(int (*next)(void *context), void *context, uint8_t *body, size_t size, size_t *length)
{
	struct reader r = {next, context, body, size, 0};

	*length = 0;
	for (;;) {
		char line[80];
		long status, count = -1;
		bool is_chunked = false;
		int problem, i;

		if (read_line(&r, line, sizeof(line)))
			return FUOTA_HTTP_NOTHING;
		status = strncmp(line, "http/1.", 7) || !line[7] ? -1 : number(line + 8, 10);
		if (status < 100 || status > 999)
			return FUOTA_HTTP_NOT_HTTP;
		for (i = 0; i < LINES_MAX; i++) {
			if (read_line(&r, line, sizeof(line)))
				return FUOTA_HTTP_NOTHING;
			if (!line[0])
				break;
			if (!strncmp(line, "content-length:", 15)) {
				count = number(line + 15, 10);
				if (count < 0)
					return FUOTA_HTTP_NOT_HTTP;
			} else if (!strncmp(line, "transfer-encoding:", 18)) {
				if (!strstr(line + 18, "chunked"))
					return FUOTA_HTTP_NOT_HTTP;
				is_chunked = true;
			}
		}
		if (i == LINES_MAX)
			return FUOTA_HTTP_NOT_HTTP;
		if (status < 200) /* such as 100 Continue: the real one is still to come */
			continue;
		if (status == 204 || status == 304)
			count = 0, is_chunked = false;
		if (!is_chunked && count < 0)
			return FUOTA_HTTP_NOT_HTTP; /* it would end with the connection, which the protocol does not allow */
		problem = is_chunked ? read_chunks(&r) : read_bytes(&r, (size_t)count);
		if (problem)
			return problem;
		if (r.length > size)
			return FUOTA_HTTP_TOO_LARGE;
		*length = r.length;
		return (int)status;
	}
}
