// Our own: Tracegale's version of this file needs Zephyr.
#pragma once
#include <stddef.h>
#include <stdint.h>

#define TG_IDENTITY_MAX 39

// The common name in a certificate, which is the device's identity. 0, or -1.
int tg_identity_from_cert(const uint8_t *der, size_t len, char *out, size_t cap);
