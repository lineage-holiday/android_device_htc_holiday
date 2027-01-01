# HTC Raider 4G (holiday) • LineageOS 14.1

Device tree for the MSM8660 HTC Raider 4G (Bell). The product is
`lineage_holiday-userdebug`. HTC's common files are folded in, so no other
device tree is needed.

## Status

Working in my testing: display, touch, Wi-Fi, mobile data on 3G,
audio and the headphone jack, both cameras, Bluetooth, sensors and storage.

- **LTE is disabled.** The LTE modem's firmware can crash and reboot the phone.
  See "Modem crashes and network type" in [TESTING.md](TESTING.md).
- **Do not rely on this phone for emergency calls.** They are untested.
- Other camera2 apps may show no preview. The included Camera app works.
- The kernel is Linux 3.0 and Android 7.1 no longer gets security updates. The
  kernel has fixes for several well-known root exploits, but not for every
  known flaw.

TESTING.md records how each part was fixed and what was tested.

## Before installing

Back up p19, p20, p25, p26, p27 and p28 before the first boot. They hold the
modem's settings and IMEI, and the modem writes to them. Keep the copies
private.

Always flash boot.img and the system image from the same build. The Wi-Fi
module is in boot.img and only loads on the kernel it was built with. On an
S-ON phone, recovery may be unable to write boot, so flash boot.img with
fastboot.

## Building

Use a Linux host set up for Android 7.1: OpenJDK 8, Python 2.7 as the build's
`python`, Python 3 for Repo and the tools here, and at least 150 GB free on a
case-sensitive filesystem.

```bash
repo init -u https://github.com/LineageOS/android.git -b cm-14.1
mkdir -p .repo/local_manifests
curl -Lo .repo/local_manifests/holiday.xml https://raw.githubusercontent.com/lineage-holiday/android_device_htc_holiday/cm-14.1/holiday.xml
repo sync -c -j4
```

The cameras also need changes to two LineageOS projects that holiday.xml does
not replace. Use the cm-14.1 branches of these forks:

| Path | Fork |
|---|---|
| frameworks/av | https://github.com/lineage-holiday/android_frameworks_av |
| packages/apps/Camera2 | https://github.com/lineage-holiday/android_packages_apps_Camera2 |

Then check the tree, build, and check the result:

```bash
python3 device/htc/holiday/tools/check.py
source build/envsetup.sh
lunch lineage_holiday-userdebug
mka bacon
python3 device/htc/holiday/tools/check-kernel.py
python3 device/htc/holiday/tools/check-images.py
```

The build does not regenerate system/build.prop when only device.mk changes.
Use a clean output directory after changing properties.

## Tools

| Script | Use |
|---|---|
| tools/check.py | Checks the source tree before a build |
| tools/check-kernel.py | Checks the built boot.img against the Wi-Fi module |
| tools/check-images.py | Checks image sizes, headers and required files |
| tools/collect.sh | Read-only inventory of a connected phone |
| tools/capture-restart.py | Logs a freeze or restart over adb |
| tools/test-audio.sh | Tests the audio HAL on the host with a simulated mixer |

Review any phone log for private information before sharing it.

## Hardware

| Item | Selection |
|---|---|
| CPU | 32-bit ARMv7-A NEON, Scorpion |
| Screen | 540 × 960 at 240 dpi |
| Boot header | 2048-byte pages, base 0x48000000, ramdisk 0x49000000 |
| eMMC | boot p22, recovery p23, system p29, data p34, cache p35 |
| Removable storage | SDCC3 via vold |
| Wi-Fi | BCM4330 B1 or B2 firmware by chip revision, bcmdhd module in the boot ramdisk, calibration from /proc/calibration |

p29 has 2097151 sectors. Rounded down to 128 KiB flash blocks, the system image
limit is 1073610752 bytes. The build changes no partition boundaries. Leave the
old FAT partition p36 alone.

## Source history and licenses

The product layout started from the Samsung Celox 14.1 trees. HTC and the
CyanogenMod HTC trees supply the boot layout, kernel, calibration, input files,
LED wiring and USB IDs. [SOURCES.md](SOURCES.md) lists every source. Kernel
changes follow the Linux kernel's GPLv2 licensing. Retain the upstream notices
on imported files. This tree does not contain the proprietary libraries.
