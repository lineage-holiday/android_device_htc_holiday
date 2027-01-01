# HTC Raider 4G (holiday) • LineageOS 14.1

Experimental source port for the MSM8660 HTC Raider 4G. The product is
`lineage_holiday-userdebug`. This is a standalone device tree with the HTC
common files it uses folded in. It has no Samsung hardware or vendor dependency.

**Source archive only.** An earlier build reached the welcome screen.
The post-boot fixes in this revision still need a full build and handset test.
Check [TESTING.md](TESTING.md) for what was built and what remains.

This revision adds PMEM graphics, tinyalsa audio, Qualcomm RPC GPS,
camera and sensor compatibility libraries and read-only firmware mounts.
The external modem is now started at boot, with HTC's storage server and
network manager and a libril that matches HTC's RIL. Mobile data works
on 3G. LTE also connects, but is disabled because the modem firmware can crash
and reboot the phone; see TESTING.md. Calls, SMS and emergency calling are untested. Do not rely on
them. Back up p19, p20,
p25, p26, p27 and p28 before the first boot, since the modem writes to them.

If upgrading, back up your previous device directory outside the source
tree and extract this one into a clean location. Reuse the prepared HTC
kernel. Use a clean build output directory to avoid stale HALs.

## Updating after Settings and Bluetooth crashes

Use a fresh output directory to rebuild the 32-bit linker, Bluetooth stack
and system properties together. Keep the existing kernel changes. There
is no additional kernel patch for these post-boot crashes. Replacing only
an APK or boot.img will leave the old linker in place.

Before reproducing a restart, connect one USB-debugging-authorized phone.
From the Android root on the host run the following command and leave it
running through the freeze and reconnection.

```bash
python3 device/htc/holiday/tools/capture-restart.py --seconds 180 > holiday-restart.txt
```

This samples uptime, process IDs and selected logs, retries if ADB disconnects,
and compares boot IDs without printing them. Review logs before sharing.
The previous log ended before the reported restart. See TESTING.md for
limitations and expected results.

## Updating after the DispSync boot loop

The latest change updates gralloc and SurfaceFlinger’s queue setting. Rebuild
system and boot together from a fresh output directory. Updating only the
kernel leaves the faulty display code in system. Run the preparation script
even on the existing kernel fork. It recognizes the base patch and applies
the included debuggerd fix if missing. The separate kernel patch is optional
when using this script. No repartition or data wipe is needed for this change.

After the build, verify the images and run the read-only capture below on
the next boot. Confirm that the bootloader actually loads the matching boot
image. See TESTING.md for expected log output.

```bash
python3 device/htc/holiday/tools/check-kernel.py
python3 device/htc/holiday/tools/check-images.py out/target/product/holiday 2097151
bash device/htc/holiday/tools/collect.sh > holiday-inventory.txt
```

## Build from a clean source directory

Use a Linux build host set up for Android 7.1 with OpenJDK 8, Python 2.7 as
the build's `python`, Python 3 for Repo and the checker, Git, Repo, Perl,
GNU Make and standard Android host dependencies. Budget at least 150 GB free.
Use a case-sensitive filesystem. Start with the downloaded archive outside
the checkout and adjust the archive path below.

```bash
repo init -u https://github.com/LineageOS/android.git -b cm-14.1
mkdir -p device/htc .repo/local_manifests
unzip /path/to/holiday-postboot-fix.zip -d device/htc
cp device/htc/holiday/holiday.xml .repo/local_manifests/holiday.xml
repo sync -c -j4
bash device/htc/holiday/tools/prepare.sh
python3 device/htc/holiday/tools/check.py
bash device/htc/holiday/tools/test-audio.sh
source build/envsetup.sh
lunch lineage_holiday-userdebug
mka libcameraface libholiday_camera_sensors libholiday_adreno
mka gralloc.msm8660 audio.primary.msm8660 gps.holiday libholiday_camera libholiday_vectors
mka bootimage recoveryimage
mka bacon
python3 device/htc/holiday/tools/check-kernel.py
python3 device/htc/holiday/tools/check-images.py
```

With an existing checkout, place the tree at `device/htc/holiday` and start
with the manifest copy. Resolve any existing projects at the three paths
in `holiday.xml` before syncing. For a manually unpacked device, roomservice
may report that the device is absent from the manifest. The local manifest
supplies all external device dependencies. Verify the lunch banner says
`TARGET_PRODUCT=lineage_holiday` and `TARGET_CPU_VARIANT=scorpion`.

The preparation script uses `git apply` in `kernel/htc/msm8660`. It checks
before applying, recognizes an already applied patch and leaves changes
uncommitted. Keep these changes when syncing. It adds a separate defconfig
and leaves HTC's original `holiday_defconfig` intact. The patch adapts the
3.0 kernel to GCC 4.9 and modern Perl, fixes the Holiday GPIO loop and driver
copy lengths, and ports the Celox SELinux policy 30 reader and extended ioctl
permissions. It does not import Samsung board drivers or disable enforcement.

Expected Android build output directory is `out/target/product/holiday/`.
The measured p29 capacity is 2097151 sectors (1073741312 bytes). Rounding
down to 128 KiB flash blocks gives a 1073610752-byte image limit. Verify the
partition label and size on the intended handset before flashing. From an
authorized recovery with ADB, run the following from the build host.

```bash
adb shell cat /proc/emmc
sectors=$(adb shell cat /sys/class/block/mmcblk0p29/size | tr -d '\r')
python3 device/htc/holiday/tools/check-kernel.py
python3 device/htc/holiday/tools/check-images.py out/target/product/holiday "$sectors"
```

Stop if p29 is not system or has fewer than 2096896 sectors. The build
limit changes no partition boundaries. Sparse image file sizes do not
establish the capacity. Rebuild boot and system together after policy
changes. Confirm that the bootloader actually loads the new boot image.

## Rebuilding after the camera and ART changes

Use a fresh output directory for the first rebuild. The Linux build now
precompiles the boot class path. Keep boot and system from the same build.
Run the image and kernel checkers above before testing. The camera conversion needs
Python 3 and the exact vendor revision in holiday.xml. See TESTING.md for
runtime checks and known limitations.

## Kernel-only build

After syncing and applying the patch, run from the Android source root.

```bash
kernel="$PWD/kernel/htc/msm8660"
out="$PWD/out/holiday-kernel"
tool="$PWD/prebuilts/gcc/linux-x86/arm/arm-linux-androideabi-4.9/bin/arm-linux-androideabi-"
mkdir -p "$out"
make -C "$kernel" O="$out" ARCH=arm CROSS_COMPILE="$tool" holiday_lineage_defconfig
make -C "$kernel" O="$out" ARCH=arm CROSS_COMPILE="$tool" headers_install
make -j4 -C "$kernel" O="$out" ARCH=arm CROSS_COMPILE="$tool" zImage modules
```

The raw zImage and Wi-Fi module are build intermediates. Neither is a
flashable Android boot image.

## Hardware assumptions

| Item | Selection |
|---|---|
| CPU | 32-bit ARMv7-A NEON, Scorpion |
| Screen | 540 × 960 at 240 dpi |
| Boot header | 2048-byte pages, base 0x48000000, ramdisk 0x49000000 |
| eMMC | boot p22, recovery p23, system p29, data p34, cache p35 |
| Removable storage | SDCC3 via vold |
| Wi-Fi | BCM4330 B1 or B2 firmware by chip revision, bcmdhd module in the boot ramdisk, calibration from /proc/calibration |

The old tree's 20,044,333,056-byte userdata value is implausible for a
16 GB Raider. No cache or userdata image size is assumed. The legacy FAT
partition p36 is left untouched. Do not format or repartition it. Before
any hardware trial compare the exact handset's recovery partition list,
block sizes and original boot header with this table, and preserve backups.
There is no assertion for a Galaxy S II or another HTC variant.

## Source history and licenses

The new product follows the Celox 14.1 product layout and Scorpion, legacy
memory, text relocation, display and HAL1 settings. The older Celox common
tree was consulted for comparison. HTC supplies boot geometry, kernel,
calibration, input files, LED wiring and USB IDs. The source references are
listed in [SOURCES.md](SOURCES.md). Kernel changes follow the Linux kernel's
GPLv2 licensing. Retain the upstream notices on imported files. The archive
does not contain TheMuppets proprietary libraries or Samsung firmware.
