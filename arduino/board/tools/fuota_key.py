# Copyright (c) 2026 PHITES, https://innotech.ph. SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
"""The signing key: ECDSA with the curve P-256 and SHA-256, which MCUboot checks.

It is written out here, and not taken from a library, because the usual ones are compiled
programs. tests/host/test_signing.py compares it with the examples in RFC 6979 and with
MCUboot's own imgtool.
"""
import base64
import hashlib
import hmac
import os
import re
import secrets
from pathlib import Path

from fuota_common import fail, notice

# --- the curve: y^2 = x^3 - 3x + b, modulo P. N points, counted from G (FIPS 186) ---

P = 2**256 - 2**224 + 2**192 + 2**96 - 1
N = 0xFFFFFFFF00000000FFFFFFFFFFFFFFFFBCE6FAADA7179E84F3B9CAC2FC632551
G = (0x6B17D1F2E12C4247F8BCE6E563A440F277037D812DEB33A0F4A13945D898C296,
     0x4FE342E2FE1A7F9B8EE7EB4A7C0F9E162BCE33576B315ECECBB6406837BF51F5)


def add(a, b):
    """The sum of two points. None is the zero point."""
    if a is None or b is None:
        return a or b
    if a[0] != b[0]:
        slope = (b[1] - a[1]) * pow(b[0] - a[0], -1, P)
    elif a[1] == b[1]:
        slope = (3 * a[0] * a[0] - 3) * pow(2 * a[1], -1, P)
    else:
        return None
    x = (slope * slope - a[0] - b[0]) % P
    return x, (slope * (a[0] - x) - a[1]) % P


def multiply(times, point):
    total = None
    while times:
        if times & 1:
            total = add(total, point)
        point = add(point, point)
        times >>= 1
    return total


def nonces(secret, digest):
    """The one-time numbers of RFC 6979. They come from the key and the message, not from chance:
    the same number for two messages would give the key away."""
    def mac(key, *parts):
        return hmac.new(key, b"".join(parts), hashlib.sha256).digest()
    seed = secret.to_bytes(32, "big") + (int.from_bytes(digest, "big") % N).to_bytes(32, "big")
    k, v = bytes(32), b"\x01" * 32
    for step in (b"\x00", b"\x01"):
        k = mac(k, v, step, seed)
        v = mac(k, v)
    while True:
        v = mac(k, v)
        yield int.from_bytes(v, "big")
        k = mac(k, v, b"\x00")
        v = mac(k, v)


def sign(secret, digest):
    """(r, s) for a SHA-256."""
    for k in nonces(secret, digest):
        if 0 < k < N:
            r = multiply(k, G)[0] % N
            s = pow(k, -1, N) * (int.from_bytes(digest, "big") + r * secret) % N
            if r and s:
                return r, s


def verify(public, digest, r, s):
    w = pow(s, -1, N)
    point = add(multiply(int.from_bytes(digest, "big") * w % N, G), multiply(r * w % N, public))
    return point is not None and point[0] % N == r


# --- how keys and signatures are written (DER) ---

INTEGER, BIT_STRING, OCTET_STRING, SEQUENCE, PUBLIC = 0x02, 0x03, 0x04, 0x30, 0xA1
EC_P256 = bytes.fromhex("301306072a8648ce3d020106082a8648ce3d030107")  # "elliptic curve, P-256"
P256 = EC_P256[-10:]
PUBLIC_START = bytes.fromhex("3059") + EC_P256 + bytes.fromhex("03420004")  # then x and y


def der(tag, *parts):
    body = b"".join(parts)
    size = bytes([len(body)]) if len(body) < 128 else bytes([0x81, len(body)])  # none is over 255 here
    return bytes([tag]) + size + body


def der_integer(n):
    return der(INTEGER, n.to_bytes(n.bit_length() // 8 + 1, "big"))


def der_items(data):
    """(tag, contents) of each item in data."""
    items, at = [], 0
    while at < len(data):
        tag, size, at = data[at], data[at + 1], at + 2
        if size & 0x80:
            count = size & 0x7F
            size, at = int.from_bytes(data[at:at + count], "big"), at + count
        if at + size > len(data):
            raise ValueError
        items.append((tag, data[at:at + size]))
        at += size
    return items


def pem(kind, data):
    text = base64.b64encode(data).decode()
    lines = [text[i:i + 64] for i in range(0, len(text), 64)]
    return "\n".join([f"-----BEGIN {kind}-----", *lines, f"-----END {kind}-----"]) + "\n"


class Key:
    def __init__(self, secret):
        self.secret = secret
        self.public = multiply(secret, G)

    def public_der(self):
        return PUBLIC_START + self.public[0].to_bytes(32, "big") + self.public[1].to_bytes(32, "big")

    def public_pem(self):
        return pem("PUBLIC KEY", self.public_der())

    def private_pem(self):
        point = self.public_der()[-65:]
        inner = der(SEQUENCE, der_integer(1), der(OCTET_STRING, self.secret.to_bytes(32, "big")),
                    der(PUBLIC, der(BIT_STRING, b"\x00", point)))
        return pem("PRIVATE KEY", der(SEQUENCE, der_integer(0), EC_P256, der(OCTET_STRING, inner)))

    def sign(self, digest):
        r, s = sign(self.secret, digest)
        if not verify(self.public, digest, r, s):
            fail("the signature is wrong")
        return der(SEQUENCE, der_integer(r), der_integer(s))


def parse_key(text, path):
    """A key from a .pem file, as imgtool ("PRIVATE KEY") or OpenSSL ("EC PRIVATE KEY") writes it."""
    found = re.search(r"-----BEGIN (EC )?PRIVATE KEY-----\s+([A-Za-z0-9+/=\s]+)-----END \1?PRIVATE KEY-----", text)
    if not found:
        fail(f"{path} is not a .pem key")
    try:
        items = der_items(der_items(base64.b64decode(found[2]))[0][1])
        curve = b""
        if not found[1]:
            curve = items[1][1]
            items = der_items(der_items(items[2][1])[0][1])
        curve += b"".join(contents for tag, contents in items if tag == 0xA0)
        secret = int.from_bytes(items[1][1], "big")
        if P256 not in curve or not 0 < secret < N:
            raise ValueError
    except (ValueError, IndexError):
        fail(f"{path} is not an ECDSA P-256 key")
    return Key(secret)


# --- which key ---

KEY_NAME = "fuota-signing-key.pem"
ENCRYPTION_NAME = "fuota-encryption-key.pem"


def own_key_path(sketch, name=KEY_NAME, variable="FUOTA_KEY"):
    """$FUOTA_KEY, or else the key in the sketch's folder, or else the one in the home folder."""
    if os.environ.get(variable):
        return Path(os.environ[variable])
    if sketch and Path(sketch, name).is_file():
        return Path(sketch, name)
    return Path.home() / name


def encryption_key_path(sketch):
    return own_key_path(sketch, ENCRYPTION_NAME, "FUOTA_ENCRYPTION_KEY")


def load_key(which, development_key, sketch):
    in_sketch = Path(sketch, KEY_NAME) if sketch else None
    if which == "own":
        path = own_key_path(sketch)
        if not path.exists():
            if os.environ.get("CI"):  # boards out there would refuse what a new key signs
                fail(f"there is no signing key at {path}, and an automatic build must not make a new one")
            new_keys(path, encryption_key_path(sketch))
        notice(f"signed with your key, {path}")
        if path == in_sketch:
            notice("*** THE KEY IS IN THE SKETCH'S FOLDER. It goes along when you copy, zip or share that")
            notice("*** folder, or put it in Git. Whoever has it can make updates for your boards.")
    elif which == "dev":
        path = Path(development_key)
        if in_sketch and in_sketch.is_file():
            notice("the key in the sketch's folder is NOT used: this is a test build with the development key.")
    else:
        fail(f'unknown key "{which}"')
    return parse_key(path.read_text("ascii", "replace"), path)


def load_encryption_key(which, development_key, sketch, wanted):
    """The key that boards open encrypted updates with, or None. It is only ever made together with
    the first signing key, or when the user asks for it: with another one than the boards have,
    they would refuse every encrypted update."""
    if which == "dev":
        return parse_key(Path(development_key).read_text("ascii"), development_key)
    path = encryption_key_path(sketch)
    if wanted == "newkey":
        if path.exists():
            fail(f"there is an encryption key already, {path}.\n"
                 "             It stays as it is. Now choose Tools > Updates > Signed, or Signed and encrypted.")
        if os.environ.get("CI"):
            fail("an automatic build must not make a new encryption key")
        write_key(path)
        notice(f"*** MADE A NEW ENCRYPTION KEY: {path}")
        notice("*** Back it up and keep it secret, next to your signing key. Boards can open encrypted")
        notice("*** updates after an Upload with it. Now choose Tools > Updates > Signed and encrypted.")
    if path.exists():
        return parse_key(path.read_text("ascii", "replace"), path)
    if wanted == "encrypted":
        fail(f"there is no encryption key at {path}.\n"
             "             If you have a copy, put it there. Boards can only open what is made with the key they have.\n"
             "             If you never had one, choose Tools > Updates > Make an encryption key, once.")
    notice("no encryption key, so a board cannot open encrypted updates after this Upload. Signed ones work.")
    return None


def write_key(path):
    key = Key(secrets.randbelow(N - 1) + 1)
    # Only for you to read, and never over a key that is there.
    with open(os.open(path, os.O_WRONLY | os.O_CREAT | os.O_EXCL, 0o600), "w", encoding="ascii", newline="\n") as f:
        f.write(key.private_pem())


def new_keys(path, encryption_path):
    """The very first build: both keys, so that every board can open encrypted updates later."""
    write_key(path)
    notice(f"*** MADE A NEW SIGNING KEY: {path}")
    if not encryption_path.exists():
        write_key(encryption_path)
        notice(f"*** AND AN ENCRYPTION KEY: {encryption_path}")
    notice("*** Back up both and keep them secret. Without the signing key, boards that have it take")
    notice("*** no more updates, only Upload. If you already have keys, put them there instead.")
