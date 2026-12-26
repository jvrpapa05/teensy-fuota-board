#!/usr/bin/env bash
# Make the signing key, once. Every board accepts only images signed with the key whose
# public half was in its MCUboot, so a new key means flashing all of them over USB.
set -euo pipefail
. "$(dirname "${BASH_SOURCE[0]}")/versions.sh"
key="$REPO_DIR/keys/signing-key.pem" pub="$REPO_DIR/keys/signing-key.pub.pem"
[[ ! -e "$key" && ! -e "$pub" ]] || die "there is a key already in keys/"
umask 077
"$TOOLS_DIR/venv/bin/imgtool" keygen -k "$key" -t ecdsa-p256
"$TOOLS_DIR/venv/bin/imgtool" getpub -k "$key" -e pem > "$pub"
chmod 644 "$pub"
echo "Made $key (secret: back it up, never commit it) and $pub (commit it)."
