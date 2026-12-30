#!/bin/sh
set -eu

for arg in "$@"; do
  case "$arg" in
    -h|--help)
      cat <<'HELP'
Usage: benchmark.sh [OPTIONS]
Options:
  -h, --help           Show this help and exit
  -s, --scene NAME     Select messy (default), aligned, scrolling, wrapping,
                       zoom, typing, clipping, sparse, colors or all
  -r, --renderer API   Use gl (default) or vk for both frameworks
  -f, --frames N       Measure N events per scene (default 600)
  -w, --warmup N       Warm up for N events per scene (default 120)
HELP
      exit 0
      ;;
  esac
done

cd "$(dirname "$0")/../profiling"
export CC="${CC:-cc}"
mkdir -p .cache
if [ "${RUNARA_AUDIT:-0}" = 1 ]; then
  if [ ! -f .cache/runara-audit/meson.build ]; then
    echo 'Expected a local Runara checkout in profiling/.cache/runara-audit' >&2
    exit 1
  fi

  mode=audit
  define=-DRUNARA_AUDIT
elif [ -f ../runara-5.10.1/meson.build ]; then
  mode=local
  define=-DRUNARA_LOCAL
else
  mode=upstream
  define=
fi

nob=.cache/nob-$mode
if [ ! -x "$nob" ] || [ nob.c -nt "$nob" ] || [ ../third_party/nob.h -nt "$nob" ]; then
  "$CC" -std=c11 -O2 $define -o "$nob" nob.c
fi

"$nob" >&2
exec ".cache/$mode-release/benchmark" "$@"
