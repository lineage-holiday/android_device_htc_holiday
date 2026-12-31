#!/usr/bin/env python3
"""Read the actual built Holiday boot image and check it against the WLAN module."""
from pathlib import Path
import re
import struct
import sys
import zlib


def require(ok, message):
    if not ok:
        raise SystemExit(message)


def inflate(blob, marker, limit):
    for match in re.finditer(re.escape(marker + b'\x1f\x8b\x08'), blob):
        inflater = zlib.decompressobj(31)
        try:
            raw = inflater.decompress(blob[match.end() - 3:], limit)
        except zlib.error:
            continue
        if inflater.eof:
            return raw
    raise SystemExit("Missing or invalid gzip payload for " + (marker.decode() or "zImage"))


out = Path(sys.argv[1] if len(sys.argv) > 1 else 'out/target/product/holiday')
boot = out / 'boot.img'
module = out / 'root/lib/modules/bcmdhd.ko'
require(boot.is_file() and module.is_file(), "Expected boot.img and root/lib/modules/bcmdhd.ko")
with boot.open('rb') as stream:
    header = stream.read(2048)
    require(len(header) == 2048 and header[:8] == b'ANDROID!', "Missing Android boot header")
    size, kaddr, rsize, raddr, _, _, tags, page = struct.unpack_from('<8I', header, 8)
    require((kaddr, raddr, tags, page) == (0x48008000, 0x49000000, 0x48000100, 2048),
            "Wrong Holiday boot addresses or page size")
    require(0 < size < 16777216 and rsize > 0, "Invalid kernel or ramdisk size")
    zimage = stream.read(size)
    require(len(zimage) == size and zimage[36:40] == b'\x18\x28\x6f\x01', "Expected ARM zImage")
    stream.seek(page + (size + page - 1) // page * page)
    ramdisk = inflate(stream.read(rsize), b'', 64 << 20)
raw = inflate(zimage, b'', 32 << 20)
config = set(inflate(raw, b'IKCFG_ST', 1 << 20).decode().splitlines())
expected = {'CONFIG_' + name + '=y' for name in (
    'MACH_HOLIDAY', 'ARCH_MSM8X60', 'FB_MSM', 'FB_MSM_TRIPLE_BUFFER',
    'FB_MSM_MIPI_NOVATEK_CMD_QHD_PT', 'FB_MSM_MIPI_ORISE_CMD_QHD_PT',
    'MSM_KGSL', 'GENLOCK_MISCDEVICE', 'ANDROID_PMEM', 'ANDROID_BINDER_IPC',
    'ASHMEM', 'EXT4_FS_SECURITY', 'SECURITY_SELINUX', 'ANDROID_RAM_CONSOLE')}
expected.update(('CONFIG_BCMDHD=m', 'CONFIG_PHYS_OFFSET=0x48000000'))
require(expected <= config, 'Missing kernel settings: ' + ', '.join(sorted(expected - config)))
version = re.search(rb'Linux version ([^ \0]+) ', raw)
require(version, 'Missing kernel release')
release = version.group(1)
require(b'vermagic=' + release + b' ' in module.read_bytes(), 'bcmdhd.ko kernel release mismatch')
require(module.read_bytes() in ramdisk, 'boot.img ramdisk lacks the current bcmdhd.ko')
print('Kernel and WLAN release:', release.decode())
print('Holiday boot geometry and', len(expected), 'embedded kernel settings passed.')
