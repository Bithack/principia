#!/bin/bash
set -e

VER="2026-12-03"

URL="https://curl.se/ca/cacert-${VER}.pem"
OUTPUT="cacert.h"
TMP="$(mktemp)"

trap 'rm -f "$TMP"' EXIT

curl --fail --location --silent --show-error "$URL" -o "$TMP"

{
    echo '#pragma once'
    echo
    echo 'static const char cacert_pem[] = {'
    sed 's/\\/\\\\/g; s/"/\\"/g; s/$/\\n"/; s/^/"/' "$TMP"
    echo '};'
} > "$OUTPUT"

echo "Generated $OUTPUT"
