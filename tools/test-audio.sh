#!/usr/bin/env bash
set -eu
binary=$(mktemp)
trap 'rm -f "$binary"' EXIT
cc -std=gnu11 -Isystem/core/include -Ihardware/libhardware/include \
  -Isystem/media/audio/include -Iexternal/tinyalsa/include \
  device/htc/holiday/tools/audio-test.c -pthread -ldl -o "$binary"
"$binary"
