# Copyright (c) 2026 PHITES, https://innotech.ph. SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
"""Encrypts an update so that only boards with the encryption key can open it, as MCUboot wants
it: the code with AES-128 in counter mode, under a key that is new for every build, and that key
locked for the boards (ECIES with P-256, HKDF and HMAC).

It is written out here for the same reason as fuota_key.py. tests/host/test_encrypt.py compares
it with the examples in FIPS 197, SP 800-38A and RFC 5869, and lets imgtool open the result.
"""
import hashlib
import hmac
import secrets

from fuota_key import N, Key, multiply

# The private key that bootloader/build.sh builds into MCUboot. with_encryption_key() replaces it.
PLACEHOLDER = b"FUOTA placeholder, gets replaced"


def _tables():
    """The S-box of AES, and its rounds as tables of 32-bit words."""
    p, q, sbox = 1, 1, [0] * 256
    while True:  # p runs through all numbers but 0, and q through their inverses
        p ^= (p << 1 & 255) ^ (0x1B if p & 128 else 0)
        for shift in (1, 2, 4):
            q ^= q << shift & 255
        q ^= 9 if q & 128 else 0
        x = q
        for shift in (1, 2, 3, 4):
            x ^= (q << shift | q >> 8 - shift) & 255
        sbox[p] = x ^ 0x63
        if p == 1:
            break
    sbox[0] = 0x63
    words = []
    for s in sbox:
        double = s << 1 ^ (0x11B if s & 128 else 0)
        words.append(double << 24 | s << 16 | s << 8 | double ^ s)
    return sbox, [[w >> 8 * i | (w << 32 - 8 * i & 0xFFFFFFFF) for w in words] for i in range(4)]


SBOX, (T0, T1, T2, T3) = _tables()


def round_keys(key):
    """The 44 words that AES-128 makes from its key."""
    w, constant = [int.from_bytes(key[i:i + 4], "big") for i in range(0, 16, 4)], 1
    for i in range(4, 44):
        t = w[-1]
        if i % 4 == 0:
            t = (t << 8 | t >> 24) & 0xFFFFFFFF
            t = SBOX[t >> 24] << 24 | SBOX[t >> 16 & 255] << 16 | SBOX[t >> 8 & 255] << 8 | SBOX[t & 255]
            t ^= constant << 24
            constant = constant << 1 ^ (0x11B if constant & 128 else 0)
        w.append(w[i - 4] ^ t)
    return w


def block(w, number):
    """AES-128 of one block, given and returned as a number of 128 bits."""
    a, b = number >> 96 ^ w[0], (number >> 64 & 0xFFFFFFFF) ^ w[1]
    c, d = (number >> 32 & 0xFFFFFFFF) ^ w[2], (number & 0xFFFFFFFF) ^ w[3]
    for i in range(4, 40, 4):
        a, b, c, d = (T0[a >> 24] ^ T1[b >> 16 & 255] ^ T2[c >> 8 & 255] ^ T3[d & 255] ^ w[i],
                      T0[b >> 24] ^ T1[c >> 16 & 255] ^ T2[d >> 8 & 255] ^ T3[a & 255] ^ w[i + 1],
                      T0[c >> 24] ^ T1[d >> 16 & 255] ^ T2[a >> 8 & 255] ^ T3[b & 255] ^ w[i + 2],
                      T0[d >> 24] ^ T1[a >> 16 & 255] ^ T2[b >> 8 & 255] ^ T3[c & 255] ^ w[i + 3])
    out = 0
    for i, (p, q, r, s) in enumerate(((a, b, c, d), (b, c, d, a), (c, d, a, b), (d, a, b, c))):
        word = SBOX[p >> 24] << 24 | SBOX[q >> 16 & 255] << 16 | SBOX[r >> 8 & 255] << 8 | SBOX[s & 255]
        out = out << 32 | word ^ w[40 + i]
    return out


def counter_mode(key, data, counter=0):
    """Encrypts, and also decrypts."""
    w = round_keys(key)
    blocks = -(-len(data) // 16)
    stream = b"".join(block(w, counter + i).to_bytes(16, "big") for i in range(blocks))[:len(data)]
    return (int.from_bytes(data, "big") ^ int.from_bytes(stream, "big")).to_bytes(len(data), "big")


def hkdf(secret, info, length, salt=bytes(32)):
    """RFC 5869 with SHA-256."""
    key, out, last = hmac.new(salt, secret, hashlib.sha256).digest(), b"", b""
    while len(out) < length:
        last = hmac.new(key, last + info + bytes([len(out) // 32 + 1]), hashlib.sha256).digest()
        out += last
    return out[:length]


def encrypt(code, to):
    """(the encrypted code, the entry with its key), for the boards that have the private half of
    the point `to`."""
    image_key, once = secrets.token_bytes(16), Key(secrets.randbelow(N - 1) + 1)
    shared = multiply(once.secret, to)[0].to_bytes(32, "big")
    keys = hkdf(shared, b"MCUBoot_ECIES_v1", 16 + 32)
    locked = counter_mode(keys[:16], image_key)
    tag = hmac.new(keys[16:], locked, hashlib.sha256).digest()
    return counter_mode(image_key, code), once.public_der()[-65:] + tag + locked
