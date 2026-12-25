#!/usr/bin/env bash
# Build and run the FIDO2 CTAP2 core host conformance test.
#
# The core is platform-independent; on the host the crypto layer binds to
# OpenSSL (FACTORY_FIDO_HOST_CRYPTO) and the test verifies assertions with an
# independent OpenSSL code path. Run from anywhere.
# Not in run_checks.sh: needs OpenSSL, which macOS does not have (brew install openssl@3).
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
# A folder of its own: another checkout may run its tests at the same time.
BUILD="$(mktemp -d "${TMPDIR:-/tmp}/fido2_host_test.XXXXXX")"
trap 'rm -rf "$BUILD"' EXIT
OUT="$BUILD/test"

OPENSSL_PREFIX="$(brew --prefix openssl@3 2>/dev/null || brew --prefix openssl 2>/dev/null || echo /usr/local/opt/openssl@3)"

"$ROOT/tools/build_host_program.py" --out "$OUT" -- \
    -std=c++17 -O2 -Wall -Wno-deprecated-declarations \
    -DFACTORY_FIDO_HOST_CRYPTO -DFIDO2_HOST_TEST \
    -I"$OPENSSL_PREFIX/include" -- \
    "$ROOT/fido2_core.cpp" "$ROOT/fido2_cbor.cpp" "$ROOT/fido2_crypto.cpp" \
    "$ROOT/tools/fido2_host_test.cpp" -- \
    -L"$OPENSSL_PREFIX/lib" -lssl -lcrypto

"$OUT"
