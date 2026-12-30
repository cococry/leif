#!/bin/sh
set -eu

cd "$(dirname "$0")/../profiling"
case "${1-}" in
  -h|--help)
    printf '%s\n' 'Usage: benchmark.sh [--scene messy|aligned] [-renderer gl|vk] [--frames N] [--warmup N]' \
      'The default messy scene compares Leif damage, Leif full redraws and Nuklear full redraws.' \
      'The aligned scene measures UI passes, redraws and timing for centered buttons in a blocking loop.' \
      'For aligned, --frames and --warmup count input events, including all UI work per event.' \
      'Defaults are OpenGL, 600 measured frames and 120 warmup frames per mode.'
    exit 0
    ;;
esac

export CC="${CC:-cc}"
mkdir -p .cache
if [ ! -x .cache/nob ] || [ nob.c -nt .cache/nob ] || [ ../third_party/nob.h -nt .cache/nob ]; then
  "$CC" -std=c11 -O2 -o .cache/nob nob.c
fi

.cache/nob >&2
exec .cache/release/benchmark "$@"
