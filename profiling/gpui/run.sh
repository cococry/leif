#!/bin/sh
set -eu

case "${1-}" in
  -h|--help)
    printf '%s\n' 'Usage: run.sh --build | run.sh gl|vk SCENE FRAMES WARMUP FONT' \
      'Options:' \
      '  -h, --help   Show this help and exit' \
      '      --build  Build the GPUI benchmark'
    exit 0
    ;;
esac

export CARGO_TARGET_DIR="$PWD/.cache/gpui"
layer="$CARGO_TARGET_DIR/layer"
if [ "${1-}" = --build ]; then
  mkdir -p "$layer"
  if [ ! -f "$layer/libgpui_timer.so" ] || [ gpui/timer.c -nt "$layer/libgpui_timer.so" ]; then
    "${CC:-cc}" -std=c11 -O3 -Wall -Wextra -shared -fPIC gpui/timer.c \
      -o "$layer/libgpui_timer.so" -lEGL -lGL -ldl
  fi

  cp gpui/layer.json "$layer/"
  if [ -z "${RUSTUP_TOOLCHAIN:-}" ] && command -v rustup >/dev/null &&
     ! echo 'use std::mem::DropGuard;' | rustc --crate-type lib --emit metadata -o /dev/null - 2>/dev/null &&
     rustup run nightly rustc --version >/dev/null 2>&1; then
    export RUSTUP_TOOLCHAIN=nightly
  fi

  cargo build --manifest-path gpui/Cargo.toml --release --locked >&2
  exit 0
fi

export LD_LIBRARY_PATH="$layer${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
export GPUI_X11_SCALE_FACTOR=1
case "${1-}" in
  gl)
    export LEIF_GPUI_GL=1 VK_DRIVER_FILES=/dev/null VK_ICD_FILENAMES=/dev/null
    ;;
  vk)
    unset LEIF_GPUI_GL
    export VK_ADD_LAYER_PATH="$layer"
    export VK_INSTANCE_LAYERS=VK_LAYER_LEIF_gpui_timer
    ;;
  *) exit 2 ;;
esac
shift
exec "$CARGO_TARGET_DIR/release/leif-benchmark-gpui" "$@"
