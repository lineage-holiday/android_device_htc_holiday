# Validation and bring-up status

This is a source port. A full `mka bacon`, recovery build and boot on hardware
are outstanding. The build host had roughly 7.5 GiB free, so validation used
individual upstream projects and a partial Android 7.1.2 checkout.

## Checks performed

- The LineageOS 14.1 envsetup script accepted `lunch lineage_holiday-userdebug`.
  It selected ARM, armv7-a-neon and Scorpion. The 14.1 makefiles registered
  the device modules, firmware links and STLport with their install paths.
- Applied the kernel patch twice to a fresh copy of the affected upstream
  files and compared the patched files to the build inputs. The second run
  recognized the existing changes. The compact defconfig reproduced the
  expanded configuration used for compilation.
- Cross-compiled HTC Linux 3.0.53 zImage and bcmdhd.ko with LineageOS ARM GCC
  4.9. Kernel header installation passed. Legacy kernel compiler and linker
  warnings remain, including ARM unwind table warnings.
- Compiled 39 ARM objects with Clang 19 targeting Android API 25 against
  14.1 headers, including the linker exception code. Partial links of the
  display, GPS and camera objects passed. The four hardware modules export
  the HAL module symbol. These checks do not resolve all shared library
  dependencies. Old generated RPC code still emits compiler warnings.
- Ran tools/test-audio.sh against a simulated mixer for playback, recording,
  call routing, mute and route failure cleanup. No real PCM device was used.
- Used m4 and host checkpolicy 3.8.1 to compile the normal and recovery
  userdebug policies at version 30 from the LineageOS, device and vendor/cm
  policy directories. No permissive boot parameter was added. This does
  not verify on-device labeling, kernel policy loading or runtime permissions.
- Checked the actual product copy list for 153 device, vendor, feature and
  media destinations, and parsed the device XML and five-field fstab.
- Packed a small test ramdisk and the compiled kernel with Android 7.1.2
  mkbootimg and verified kernel address 0x48008000, ramdisk 0x49000000,
  tags 0x48000100 and page size 2048. The test ramdisk contained only
  configuration and policy files. No boot image is distributed.
- Exercised the image checker with that header and synthetic sparse-image
  headers at and above the 1023.875 MiB limit. It rejected the oversized case.
  The checker only validates selected headers, sizes and installed paths.

## First handset log

The reported eng build reached enforcing Android userspace. SurfaceFlinger
aborted 14 times after the EGL loader hit execmod denials. The device policy
now permits text relocations on system_file for graphics clients including
app domains and selected legacy HAL services. This weakens executable memory
protections. SELinux remains enforcing. The policy also labels data and
cache for fsck and allows the battery daemon to receive kernel events.
A libgui alias supplies the legacy library name requested by libcamerapp.
Camera ABI and display operation still require a handset test.

The same log shows an invalid ELF header in the generated boot.oat under
/data/dalvik-cache. Recheck after the restart loop stops. If it persists,
check space and filesystem errors on /data before clearing only the Dalvik/ART
cache in recovery. Avoid formatting data. Capture a fresh log from early boot.

## Open hardware work

1. **Boot and recovery.** Confirm the handset's actual partition layout and
   bootloader expectations. Kernel 3.0 lacks multiple later Android security
   interfaces, including seccomp filtering and modern Binder security hooks.
   Review early init, SELinux, USB and mount logs before any daily use.
2. **Display.** The MSM8660 gralloc uses PMEM, ashmem and genlock.
   SurfaceFlinger uses the framebuffer fallback without an HWC module.
   Verify buffer allocation, Adreno 220 EGL loading and screen updates.
3. **Audio.** The tinyalsa primary HAL uses the HTC mixer routes and attempts
   to load the acoustic library. Verify card numbers, amplifier switching,
   speaker and headset at low volume, microphone capture and call routing.
   Bluetooth SCO is unverified.
4. **Cellular and GPS.** Init attempts read-only ADSP, modem and MDM mounts
   on p21, p17 and p18. Check the original firmware layout and filenames.
   The tree starts qmuxd and htcbatt and uses the platform RIL service.
   The legacy qcks loader references possible EFS partitions p20, p27 and
   p28. Leave holiday_mdm and netmgrd disabled. No raw EFS permissions
   or remote storage service are supplied. A modem port needs the stock
   partition map, verified backups, storage protocol and RIL ABI checks.
   Test the AMSS 50000 GPS service only after validating the RPC endpoints.
5. **Camera and sensors.** Legacy HAL1 and sensor binaries use per-library
   compatibility code. Verify dynamic loading, preview, capture, orientation,
   proximity and automatic brightness. Symbol compatibility alone cannot
   establish buffer layout or correct sensor values.
6. **Connectivity.** Check BCM4330 revision, BT UART and calibration.
   B1 firmware is assumed. Test Wi-Fi, Bluetooth, tethering and USB.
7. **Image fit.** Inspect the final expanded ext4 size and recovery ramdisk.
   The source checker cannot predict the final system image size.

## Read-only handset inventory

With one authorized phone already connected over ADB, run this on the host
from the Android root. It works independently of the new ROM and can be
used on the existing installation before making changes.

```bash
bash device/htc/holiday/tools/collect.sh > holiday-inventory.txt
```

Compare the eMMC sector counts multiplied by 512 with the board limits.
Partition numbers and sizes alone cannot establish partition purposes.
Missing entries can reflect access restrictions or a different kernel.
The script requests no root access, writes nothing on the handset and
does not read raw partitions. Review the report before sharing it.

## Security limits

The tree permits legacy text relocations and allows non-PIE execution
for /system/bin/qmuxd, netmgrd, qcks and ks. These exceptions weaken
exploit mitigations. The Android release and kernel are obsolete.
Keep this on a test phone and use another device for emergency calls.

## Second handset log

The EGL and GLES libraries load. SurfaceFlinger then crashes 11 times,
with nine visible errors resolving the old getDisplayInfo call in
eglsubAndroid.so. The Adreno shim supplies the two DPI values this driver
reads, using 240 dpi as an approximation. Its ARM export matches the HTC
import. Host checks covered the two offsets, adjacent bytes and invalid
inputs. Rebuild the 32-bit dynamic linker and system image together.
Check for the disappearance of the missing symbol and confirm that
SurfaceFlinger stays up. The camera face library also needs the legacy
SensorManager singleton ABI. ART reports invalid boot.oat headers twice.
Neither of those issues is resolved by this display change.

## Camera and ART follow-up

The camera adapter maps HTC's 36-byte singleton allocation to a borrowed
Nougat SensorManager. The build redirects one undefined symbol in a generated
copy of libcameraface.so so the old pointer cannot reach libgui directly.
The input digest restricts this conversion to the pinned HTC library.
The original vendor source stays unchanged. All five adapter exports matched
the generated ARM library's imports. Loading the HAL and capturing photos
still require testing. The radio client can now create its QMUX socket.
Modem loading remains disabled.

Two dex2oat processes abort after a newer process starts generating the same
boot image. This suggests overlapping compilation during restarts. On Linux,
the build now precompiles the boot class path as position-independent code.
This should reduce first-boot work. It consumes system space and does not
repair storage damage. The eng make graph selected --compile-pic and the
ARM boot.art destination. The image checker rejected a synthetic boot.oat
with an invalid ELF class. A complete image and actual boot remain untested.

After rebuilding, collect these read-only checks from the phone.

```bash
adb shell getprop sys.boot_completed
adb shell getprop init.svc.surfaceflinger
adb shell ls -l /system/framework/arm/boot.art /system/framework/arm/boot.oat
adb shell df /data /system
adb logcat -b all -d | grep -E 'cannot locate symbol|Fatal signal|EI_CLASS|GenerateImage|CameraService|SurfaceFlinger'
```

If boot completes, test both cameras and screen rotation. If dex2oat
still aborts, check free space, filesystem errors and the actual image
paths before considering cache changes. Preserve user data.

## Third handset log and kernel audit

The 61-second Android log shows 13 distinct SurfaceFlinger processes failing
in DispSync and VSyncThread with SIGFPE. The same service manager and radio
processes persist between crashes. EGL initializes the Adreno 220 and the
shader cache builds. This capture contains no kernel panic. It cannot rule
out a separate reboot outside the capture interval.

The framebuffer reported 1718449024 Hz. In the previous HAL,
fb_var_screeninfo.reserved[4] reads past the four entries in the Nougat
header. The first four bytes of the adjacent msmfb40_90201 ID interpreted
as a little-endian word and converted to float match that value exactly.
The HTC msm_fb driver does not provide FPS there. HWComposer_hwc1.cpp
truncates 1e9 / fps to zero nanoseconds and then uses the period in a
remainder operation. The two supported qHD command-mode panel drivers
set lcd.refx100 to 6096. The HAL uses this 60.96 Hz driver setting for
software vsync. Actual optical refresh has not been measured.

The kernel advertises 540 x 960, virtual 544 x 2880, RGBA and three
pages. The old setup asked for a taller mode using the visible width and
requested unsupported color offsets. The new path validates the native
mode and pans to rows 0, 960 or 1920 via FBIOPAN_DISPLAY. It keeps all
three pages. The framework queue setting of 2 limits the consumer to
one acquired buffer, leaving room for the producer and async slot.

The kernel change addresses crash reporting only. For rt_tgsigqueueinfo,
the sender must match both process and thread to replay SI_TKILL or
nonnegative codes. A host test with stubbed signal delivery checked
self, sibling, foreign and invalid targets. Real tombstone delivery still
needs handset validation.

Run the regression on a Linux host from the device directory.

```bash
c++ -std=c++11 -Wall -Wextra -Werror -fsanitize=undefined tools/test-framebuffer.cpp -o /tmp/holiday-fb-test
/tmp/holiday-fb-test
```

Look for a 60.96 Hz refresh log and stable SurfaceFlinger PID. Confirm
sys.boot_completed reaches 1. Check for pan errors, allocation failures
and any new fatal signals. If uptime resets, capture /proc/last_kmsg
from recovery if available and review for private information before
sharing. The capture still shows the rild socket denial addressed in
the previous policy change. Check that the new boot image is in use.
Neither camera nor telephony success can be inferred from this log.
