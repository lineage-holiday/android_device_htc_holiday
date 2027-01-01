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
    subprocess.run(["python3", str(device / "compat/oemcamera-import.py"),
                    "vendor/htc/holiday/proprietary/lib/liboemcamera.so",
                    str(Path(tmp) / "liboemcamera.so")], check=True)

for key, value in {"WITH_DEXPREOPT": "true", "WITH_DEXPREOPT_PIC": "true",
                   "WITH_DEXPREOPT_BOOT_IMG_ONLY": "true",
                   "NUM_FRAMEBUFFER_SURFACE_BUFFERS": "2",
                   "TARGET_DEVICE": "holiday", "TARGET_CPU_VARIANT": "scorpion",
                   "TARGET_KERNEL_SOURCE": str(kernel), "BOARD_KERNEL_BASE": "0x48000000",
                   "BOARD_KERNEL_PAGESIZE": "2048", "POLICYVERS": "30",
                   "TARGET_NEEDS_PLATFORM_TEXT_RELOCATIONS": "true"}.items():
    require(get(key) == value, "Unexpected " + key)

bt = Path(get("BOARD_BLUETOOTH_BDROID_BUILDCFG_INCLUDE_DIR")) / "bdroid_buildcfg.h"
require(bt.is_file() and "#define KERNEL_MISSING_CLOCK_BOOTTIME_ALARM TRUE" in bt.read_text(),
        "Bluetooth needs the CLOCK_BOOTTIME fallback")
require("config.disable_atlas=true" in get("PRODUCT_PROPERTY_OVERRIDES").split(),
        "Shared HWUI atlas must be disabled for Holiday PMEM")
# Nougat's dumpvar uses unquoted shell echo. Use Make's info function
# for the linker list because its pipe separators are shell operators.
rules = "holiday-linker-check:\n\t@$(info HOLIDAY_SHIMS=$(LINKER_FORCED_SHIM_LIBS)):\n"
output = subprocess.check_output(["make", "-s", "-f", "build/core/config.mk", "-f", "-",
                                  "holiday-linker-check"], env=env, input=rules, universal_newlines=True)
shims = set(next(line.split("=", 1)[1] for line in output.splitlines()
                 if line.startswith("HOLIDAY_SHIMS=")).split(":"))
gles = "/system/lib/egl/libGLESv2_adreno200.so"
helpers = ("egl/eglsubAndroid.so", "egl/libq3dtools_adreno200.so", "libsc-a2xx.so")
for helper in helpers:
    require(gles + "|/system/lib/" + helper in shims, "Missing EGL preload " + helper)
require("/system/lib/egl/eglsubAndroid.so|libholiday_adreno.so" in shims,
        "Missing legacy display query shim")

budget = int(get("BOARD_SYSTEMIMAGE_PARTITION_SIZE"))
flash_block = int(get("BOARD_FLASH_BLOCK_SIZE"))
require(budget == (2097151 * 512 // flash_block) * flash_block,
        "Check system budget against the measured p29 capacity")
print("System image budget %d bytes, requires at least %d sectors on p29" % (budget, budget // 512))
config = kernel / "arch/arm/configs" / get("TARGET_KERNEL_CONFIG")
require(config.is_file(), "Run tools/prepare.sh before checking the tree")
for setting in ("CONFIG_MACH_HOLIDAY=y", "CONFIG_BCMDHD=m", "CONFIG_SECURITY_SELINUX=y",
                "CONFIG_FB_MSM_TRIPLE_BUFFER=y", "CONFIG_MSM_KGSL=y",
                "CONFIG_GENLOCK_MISCDEVICE=y", "CONFIG_ANDROID_BINDER_IPC=y"):
    require(setting in config.read_text().splitlines(), "Missing " + setting)
for patch in ("holiday.patch", "holiday-debuggerd.patch"):
    subprocess.run(["git", "apply", "--reverse", "--check",
                    str((device / "kernel" / patch).resolve())], cwd=kernel, check=True)
for panel in ("novatek", "orise"):
    driver = kernel / ("drivers/video/msm/mipi_%s_cmd_qhd_pt.c" % panel)
    require("pinfo.lcd.refx100 = 6096;" in driver.read_text(),
            "Review framebuffer timing for " + panel)

packages = set(get("PRODUCTS." + get("INTERNAL_PRODUCT") + ".PRODUCT_PACKAGES").split())
needed = set("lights.msm8660 gralloc.msm8660 libmemalloc libgenlock gps.holiday libstlport "
             "audio.primary.msm8660 holiday_firmware_links libholiday_camera libholiday_vectors libholiday_adreno "
             "libcameraface liboemcamera libholiday_camera_sensors".split())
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
for name in ("holiday_mdm", "rmt_storage", "netmgrd"):
    section = radio.partition("service " + name + " ")[2].split("\nservice ")[0]
    require(section and "disabled" not in section.split(), "Missing autostart of " + name)
# The modem's own partitions. A wrong number here would let it write elsewhere.
command = radio.partition("service rmt_storage ")[2].splitlines()[0].split()
require(command == ["/system/bin/rmt_storage"] +
        ["NULL" if n is None else "/dev/block/mmcblk0p%d" % n for n in (25, 26, 19, None, 27, 28, 20)],
        "Check the rmt_storage partitions")
require(get("BOARD_PROVIDES_LIBRIL") == "true", "The HTC RIL needs the libril in this tree")
for path in device.rglob("*.xml"):
    ET.parse(str(path))
rows = [line.split() for line in Path(copies["root/fstab.holiday"]).read_text().splitlines()
        if line.strip() and not line.startswith("#")]
require(all(len(row) == 5 for row in rows), "Invalid fstab field count")
for mount, number in {"boot":22, "recovery":23, "system":29, "data":34, "cache":35}.items():
    found = [row[0] for row in rows if row[1] == "/" + mount]
    require(found == ["/dev/block/mmcblk0p%d" % number], "Check " + mount)
print("Holiday product, kernel patch, XML, fstab and %d copy destinations checked." % len(copies))
