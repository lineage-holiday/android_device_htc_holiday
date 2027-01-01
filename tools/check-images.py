#!/usr/bin/env python3
"""Read-only checks on a completed Holiday build. Never opens a device node."""
from pathlib import Path
import re
import struct
import sys

out = Path(sys.argv[1] if len(sys.argv) > 1 else "out/target/product/holiday")

def check(condition, message):
    if not condition:
        raise SystemExit(message)

board = (Path(__file__).resolve().parents[1] / "BoardConfig.mk").read_text()
match = re.search(r"^BOARD_SYSTEMIMAGE_PARTITION_SIZE\s*:=\s*([0-9]+)\s*$", board, re.M)
check(match, "Missing numeric system image limit")
budget = int(match.group(1))
if len(sys.argv) > 2:
    check(sys.argv[2].isdigit(), "Expected p29 size in 512-byte sectors")
    check(int(sys.argv[2]) * 512 >= budget, "p29 is smaller than the configured system image budget")
else:
    print("Physical size unverified. Confirm p29 has at least %d sectors." % (budget // 512))

for image, limit in (("boot.img", 16777216), ("recovery.img", 16776192)):
    path = out / image
    check(path.is_file(), "Missing " + str(path))
    size = path.stat().st_size
    with path.open("rb") as stream:
        header = stream.read(1632)
    check(len(header) == 1632, image + " has a short header")
    magic, ks, ka, rs, ra, ss, sa, tags, page, dt, version = struct.unpack_from("<8s10I", header)
    check(magic == b"ANDROID!" and (ka, ra, tags, page) ==
          (0x48008000, 0x49000000, 0x48000100, 2048), image + " has unexpected geometry")
    check(b"androidboot.hardware=holiday" in header[64:576], image + " has wrong hardware")
    required = page + sum(((n + page - 1) // page) * page for n in (ks, rs, ss, dt))
    check(ks and rs and required <= size <= limit, image + " is truncated or oversized")
    print(image, size, "bytes,", limit - size, "bytes spare")

system = out / "system.img"
check(system.is_file(), "Missing system.img")
size = system.stat().st_size
with system.open("rb") as stream:
    header = stream.read(28)
    check(len(header) == 28, "Short system.img")
    magic, major, minor, filesz, chunksz, block, blocks, count, checksum = struct.unpack("<I4H4I", header)
    if magic == 0xed26ff3a:
        check(major == 1 and block and blocks, "Invalid sparse image header")
        size = block * blocks
    else:
        stream.seek(1080)
        check(stream.read(2) == b"\x53\xef", "Expected a sparse or ext4 system image")
check(0 < size <= budget, "Expanded system image exceeds the configured budget")
print("system.img", size, "bytes expanded")
arm = out / "system/framework/arm"
for name, prefix in (("boot.art", b"art\n"), ("boot.oat", b"\x7fELF\x01\x01")):
    path = arm / name
    check(path.is_file(), "Missing precompiled ART file " + str(path))
    with path.open("rb") as stream:
        check(stream.read(len(prefix)) == prefix, "Bad ART header in " + str(path))

linker = out / "system/bin/linker"
check(linker.is_file(), "Missing 32-bit Android linker")
binary = linker.read_bytes()
for helper in ("egl/eglsubAndroid.so", "egl/libq3dtools_adreno200.so", "libsc-a2xx.so"):
    edge = "/system/lib/egl/libGLESv2_adreno200.so|/system/lib/" + helper
    check(edge.encode() in binary, "Stale linker, missing preload for " + helper)
    check((out / "system/lib" / helper).is_file(), "Missing Adreno helper " + helper)
props = out / "system/build.prop"
check(props.is_file() and "config.disable_atlas=true" in props.read_text().splitlines(),
      "Missing config.disable_atlas=true in system/build.prop")

for f in ("lib/egl/libGLESv2_adreno200.so", "lib/libcameraface.so", "lib/liboemcamera.so", "lib/libholiday_camera_sensors.so",
          "bin/htcbatt", "bin/ks", "bin/rmt_storage", "bin/rild", "lib/libril.so", "lib/libril-qc-qmi-1.so", "bin/qcks", "bin/qmuxd", "bin/netmgrd",
          "etc/audio_policy.conf", "lib/hw/camera.default.so", "lib/hw/sensors.holiday.so",
          "lib/hw/lights.msm8660.so", "lib/libgenlock.so",
          "lib/hw/gralloc.msm8660.so", "lib/hw/audio.primary.msm8660.so", "lib/hw/gps.holiday.so",
          "lib/libsurfaceflinger_client.so", "lib/libholiday_vectors.so", "lib/libholiday_camera.so", "lib/libmemalloc.so", "lib/libholiday_adreno.so",
          "lib/libstlport.so", "lib/egl/libEGL_adreno200.so", "etc/firmware/fw_bcmdhd.bin"):
    check((out / "system" / f).is_file(), "Missing system/" + f)
# The HTC driver chooses revision-specific names after probing the chip.
for mode in ('', 'apsta_', 'p2p_'):
    for rev in ('b1', 'b2'):
        fw = out / "system/etc/firmware" / ("fw_bcm4330_" + mode + rev + ".bin")
        check(fw.is_file() and fw.stat().st_size > 0, "Missing or empty " + str(fw))
print("Image header, size and file checks passed. Hardware compatibility remains untested.")
