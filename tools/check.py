#!/usr/bin/env python3
"""Check the real 14.1 product graph and Holiday dependencies from the source root."""
from pathlib import Path
import tempfile
import os
import subprocess
import xml.etree.ElementTree as ET

device = Path("device/htc/holiday")
kernel = Path("kernel/htc/msm8660")
env = dict(os.environ, TARGET_PRODUCT="lineage_holiday", TARGET_BUILD_VARIANT="userdebug",
           CM_BUILD="holiday", CALLED_FROM_SETUP="true", BUILD_SYSTEM="build/core")

def get(name):
    return subprocess.check_output(["make", "-s", "-f", "build/core/config.mk",
                                    "dumpvar-" + name], env=env, universal_newlines=True).strip()

def require(condition, message):
    if not condition:
        raise SystemExit(message)

for dependency in ("external/stlport/Android.mk", "external/tinyalsa/Android.mk"):
    require(Path(dependency).is_file(), "Missing " + dependency)

with tempfile.TemporaryDirectory() as tmp:
    subprocess.run(["python3", str(device / "compat/camera-import.py"),
                    "vendor/htc/holiday/proprietary/lib/libcameraface.so",
                    str(Path(tmp) / "libcameraface.so")], check=True)

for key, value in {"WITH_DEXPREOPT": "true", "WITH_DEXPREOPT_PIC": "true",
                   "WITH_DEXPREOPT_BOOT_IMG_ONLY": "true",
                   "TARGET_DEVICE": "holiday", "TARGET_CPU_VARIANT": "scorpion",
                   "TARGET_KERNEL_SOURCE": str(kernel), "BOARD_KERNEL_BASE": "0x48000000",
                   "BOARD_KERNEL_PAGESIZE": "2048", "POLICYVERS": "30",
                   "TARGET_NEEDS_PLATFORM_TEXT_RELOCATIONS": "true"}.items():
    require(get(key) == value, "Unexpected " + key)

budget = int(get("BOARD_SYSTEMIMAGE_PARTITION_SIZE"))
flash_block = int(get("BOARD_FLASH_BLOCK_SIZE"))
require(budget == (2097151 * 512 // flash_block) * flash_block,
        "Check system budget against the measured p29 capacity")
print("System image budget %d bytes, requires at least %d sectors on p29" % (budget, budget // 512))
config = kernel / "arch/arm/configs" / get("TARGET_KERNEL_CONFIG")
require(config.is_file(), "Run tools/prepare.sh before checking the tree")
for setting in ("CONFIG_MACH_HOLIDAY=y", "CONFIG_BCMDHD=m", "CONFIG_SECURITY_SELINUX=y"):
    require(setting in config.read_text().splitlines(), "Missing " + setting)
subprocess.run(["git", "apply", "--reverse", "--check",
                str((device / "kernel/holiday.patch").resolve())], cwd=kernel, check=True)

packages = set(get("PRODUCTS." + get("INTERNAL_PRODUCT") + ".PRODUCT_PACKAGES").split())
needed = set("lights.msm8660 gralloc.msm8660 libmemalloc libgenlock gps.holiday libstlport "
             "audio.primary.msm8660 holiday_firmware_links libholiday_camera libholiday_vectors libholiday_adreno "
             "libcameraface libholiday_camera_sensors".split())
require(not needed - packages, "Missing packages " + str(sorted(needed - packages)))
copies = {}
for entry in get("PRODUCT_COPY_FILES").split():
    src, dest = entry.split(":")[:2]
    if not src.startswith(("device/htc/holiday/", "vendor/htc/holiday/",
                           "frameworks/native/data/etc/", "frameworks/av/media/libstagefright/data/")):
        continue
    require(Path(src).is_file(), "Missing " + src)
    require(dest not in copies or copies[dest] == src, "Conflicting " + dest)
    copies[dest] = src
require(copies.get("root/fstab.holiday") == get("TARGET_RECOVERY_FSTAB"), "fstab mismatch")
radio = Path(copies["root/init.holiday.radio.rc"]).read_text()
require("import /init.holiday.radio.rc" in Path(copies["root/init.holiday.rc"]).read_text(),
        "Missing radio init import")
for name, part in (("adsp", 21), ("modem", 17), ("mdm", 18)):
    prefix = "mount vfat /dev/block/mmcblk0p%d /firmware/%s ro " % (part, name)
    require(any(line.strip().startswith(prefix) for line in radio.splitlines()), "Check mount " + name)
for name in ("holiday_mdm", "netmgrd"):
    section = radio.partition("service " + name + " ")[2].split("\nservice ")[0]
    require("disabled" in section.split(), "Unexpected autostart of " + name)
for path in device.rglob("*.xml"):
    ET.parse(str(path))
rows = [line.split() for line in Path(copies["root/fstab.holiday"]).read_text().splitlines()
        if line.strip() and not line.startswith("#")]
require(all(len(row) == 5 for row in rows), "Invalid fstab field count")
for mount, number in {"boot":22, "recovery":23, "system":29, "data":34, "cache":35}.items():
    found = [row[0] for row in rows if row[1] == "/" + mount]
    require(found == ["/dev/block/mmcblk0p%d" % number], "Check " + mount)
print("Holiday product, kernel patch, XML, fstab and %d copy destinations checked." % len(copies))
