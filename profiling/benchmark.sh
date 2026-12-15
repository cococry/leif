#!/bin/sh
set -eu

cd "$(dirname "$0")"
case "${1-}" in
  -h|--help)
    printf '%s\n' 'Usage: benchmark.sh [-renderer gl|vk] [--frames N] [--warmup N]' \
      'Runs a messy scene with damage enabled and then with full redraws to test performance differences between them.' \
      'Defaults: gl, 600 measured frames, 120 warmup frames per mode.'
    exit 0
    ;;
esac

export CC="${CC:-cc}"
mkdir -p .cache
if [ ! -x .cache/nob ] || [ nob.c -nt .cache/nob ] || [ "nob.h" -nt .cache/nob ]; then
  "$CC" -std=c11 -O2 -o .cache/nob nob.c
fi

.cache/nob >&2
exec .cache/release/benchmark "$@"
