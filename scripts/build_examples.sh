#!/bin/sh
set -eu

cd "$(dirname "$0")/../examples"
mkdir -p ../build
"${CC:-cc}" -std=c11 -O2 -o ../build/nob nob.c
exec ../build/nob
