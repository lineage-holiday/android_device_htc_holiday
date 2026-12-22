#!/usr/bin/env python3
"""Read-only checks on a completed Holiday build. Never opens a device node."""
from pathlib import Path
import struct
import sys

out = Path(sys.argv[1] if len(sys.argv) > 1 else "out/target/product/holiday")

def check(condition, message):
    if not condition:
        raise SystemExit(message)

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
check(0 < size <= 838860800, "Expanded system image exceeds the HTC partition")
print("system.img", size, "bytes expanded")
for f in ("bin/htcbatt", "bin/ks", "bin/qcks", "bin/qmuxd", "bin/netmgrd",
          "etc/audio_policy.conf", "lib/hw/camera.default.so", "lib/hw/sensors.holiday.so",
          "lib/modules/bcmdhd.ko", "lib/hw/lights.msm8660.so", "lib/libgenlock.so",
          "lib/hw/gralloc.msm8660.so", "lib/hw/audio.primary.msm8660.so", "lib/hw/gps.holiday.so",
          "lib/libholiday_vectors.so", "lib/libholiday_camera.so", "lib/libmemalloc.so",
          "lib/libstlport.so", "lib/egl/libEGL_adreno200.so", "etc/firmware/fw_bcmdhd.bin"):
    check((out / "system" / f).is_file(), "Missing system/" + f)
print("Image header, size and file checks passed. Hardware compatibility remains untested.")
