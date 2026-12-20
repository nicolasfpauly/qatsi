#!/bin/sh
set -eu
cd "$(dirname "$0")"
sdk=$(cd "${1:?Pass absolute path to SDK ext/kennel}" && pwd)
py=${PYTHON:-python3}
if [ "${REGEN:-0}" = 1 ]; then "$py" layout.py; fi
"$py" "$sdk/tools/kennel/pack.py" "$PWD" -o "$PWD/qatsi.knl"
"$py" verify.py "$sdk"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
cc -I"$sdk/synth_sdk" -Wno-unknown-pragmas -O1 -fsanitize=address,undefined test.c -o "$tmp/test"
"$tmp/test"
"$tmp/test" impact
if [ "${DEMO:-0}" = 1 ]; then "$py" demo.py "$tmp/test" QATSI.wav; fi
