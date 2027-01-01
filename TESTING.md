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
   The HAL is audio/ in this tree, not hardware/qcom/audio. If the speaker is
   silent, play something and check `dmesg | grep set_amp`: it should print
   `ON reg1=82, reg2=0`. Kernels before the tpa2051d3 bounds fix could load
   random amplifier settings at boot (reg1=6 was seen on a silent Raider).
4. **Cellular and GPS.** Init attempts read-only ADSP, modem and MDM mounts
   on p21, p17 and p18. Check the original firmware layout and filenames.
   The tree starts qmuxd and htcbatt and uses the platform RIL service.
   The qcks loader, rmt_storage and netmgrd start at boot. See "Modem
   bring-up" below for what was tested and what was not.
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

## Camera bring-up

Tested on the handset with SELinux enforcing and temporary labels: the HAL
opens both cameras, and the Camera app starts the video mode preview.

- media_profiles.xml must exist or the Camera app crashes at launch. It
  lists 31 fps because HTC's library turns 30 into 31 and recording rejects
  a mismatch.
- Preview buffers come from /dev/pmem_adsp and JPEG encoding uses
  /dev/gemini0. Both need the labels in sepolicy/file_contexts.
- camera2.portability.force_api=1 also selects the old photo module in the
  Camera app. The camera2 emulation failed with EGL error 0x3005 here, so
  other camera2 apps may show no preview.
- Recording sound opened every DSP port and rebooted the phone until the
  capture routing fix in sound/soc/msm_1x/msm8x60-pcm.c.

- HTC's face detection is disabled in compat/camera-import.py. It waited
  forever for sensorservice, which blocked the shutter and mode switching.
- The HAL returns preview buffers from its own thread after stop_preview.
  CameraHardwareInterface waits for them before the window is removed.
- camera.hal1.plain_video=1 makes the HAL send plain, unrotated frames that
  the software encoder can read.
- The HAL ignores the camera ID and reads /sys/android_camera2/htcwc, so the
  front camera showed the rear sensor. CameraHardwareInterface now writes the
  ID to the node named by camera.hal1.id_node before it opens the camera.
- compat/oemcamera-import.py fixes a null pointer in liboemcamera.so that
  crashed the media server as soon as the front preview started.

Front photos and 640x480 video worked on the handset with the patched library
and the node written by hand. Video ran at about 7.5 fps in a dark room. The
framework write and its SELinux rule could only be tested by building them.

Photos and a 640x480 video with sound (about 21 fps) worked on the handset
with temporary patched copies of the libraries. The preview buffer wait could
only be tested by building it.

## Bluetooth bring-up

- SELinux denied Bluetooth the rfkill state node, so the BCM4330 stayed
  without power and every HCI reset timed out. init now labels the node.
- Bluetooth then stopped at BLE_ON. BluetoothManagerService only continues to
  ON after it binds the GATT service, and it skips that without the
  bluetooth_le feature. The chip reports Bluetooth 4.0 with LE, so the
  feature is now declared.
- Startup takes about 2 seconds, but took 8.5 on a busy phone. The stack's
  limit is 8, so bluetooth.enable_timeout_ms raises it to 11.

With the label and the feature applied by hand, Bluetooth switched on and off
repeatedly and found devices nearby. The init label and the longer limit need
a build. Pairing, audio, calls, file transfer and sleep are not tested.

## Accelerometer

The gyroscope worked, but the accelerometer alone gave no readings. Without
the gyroscope, the HTC HAL reads it on a timer from /dev/timerirq, and it finds
that file through a Gingerbread SortedVector. Nougat's libutils calls a
different vtable slot to compare the keys. That slot held an empty stub, so the
lookup failed and the start ioctl went to an unrelated file descriptor.

libholiday_vectors now forwards the slot to the HAL's own do_compare().
libholiday_camera shares the source but keeps the empty stub, since the camera
works with it.

With the same instructions patched into a temporary copy of the library, the
accelerometer gave readings every 70 ms on its own, and stopped in sleep.

## 3.5mm jack

The kernel detected headphones but reported h2w state 130: 2 for headphones
without a microphone, plus HTC's own 3.5mm bit. WiredAccessoryManager accepts
only 1 or 2, so audio stayed on the speaker. The h2w switch now reports only
those values.

With AudioService told about the headphones by hand, a video played through
nomic_headset_stereo_rx with the headphone amplifier on. The kernel change
needs a build. Headsets with a microphone, their buttons and calls over them
are not tested.

## Screenshots

Screenshots failed for two reasons, both in gralloc. They affected any buffer
that SurfaceFlinger allocates for a queue in another process.

- The handle came back to SurfaceFlinger with its own pid, so gralloc skipped
  registering it and used the other process's genlock descriptor number. That
  only worked when the number happened to match. Every received handle is now
  registered.
- The userspace pmem allocator unmapped the buffer everywhere once
  SurfaceFlinger freed its handle, milliseconds after allocating it. The
  reader saw zeros, so even "successful" screenshots were blank. Buffers now
  come from the kernel's pmem allocator, one file each, and stay valid until
  the last user closes them.

ro.bq.gpu_to_cpu_unsupported is not needed, and skews the image on this GPU.

With equivalent instructions patched into temporary copies of both libraries,
21 screencap runs leaked nothing, the screenshot key saved a correct image,
and camera preview and rotation still worked. Long use is not tested.

## FLAC and other FFmpeg formats

24-bit FLAC would not play. Lineage sends it to OMX.ffmpeg.flac.decoder, which
was loaded, but ACodec only uses decoders listed in media_codecs.xml, and ours
did not include media_codecs_ffmpeg.xml. It now does, after the Google lists so
those stay preferred. This also registers the other FFmpeg decoders (ALAC, APE,
WMA, AC3, DTS and some video formats), which are not tested.

With the changed file mounted over the original, a 24-bit 48 kHz FLAC played.

## USB service

Android only starts its USB service if the device declares USB host or
accessory support, and holiday declared neither. Apps that call UsbManager,
such as VLC 3.7.2, crashed, and the USB mode could not be changed. Secure adb
(userdebug and user builds) also needs the service for its authorization
prompt. Holiday now declares accessory support, which its kernel has. Host
support is not declared: the board is set to USB_PERIPHERAL and the kernel has
no usbdevfs.

PTP had no init handler, so that mode would have failed. It now has one.

With the feature mounted temporarily, VLC opened twice without crashing and
the computer saw MTP (0bb4:0dfa). PTP (0bb4:0c93) was tested by doing the
handler's writes from a shell script. Not tested: file transfers, tethering,
real accessories, modes without adb, and the secure adb prompt.

## Graphics memory fallback

The Setup Wizard crashed with EGL_BAD_ALLOC. Its pages are translucent, so
each one keeps the pages below it drawn, at 2 MB per buffer, and the 32 MB pmem
pool ran out. gralloc should then use ashmem, but mapped it with MAP_LOCKED.
SurfaceFlinger may lock only 64 KB, so that always failed with EAGAIN. The flag
is gone; this kernel has no swap, so it gained nothing.

With only that flag patched in a temporary copy of libmemalloc, the wizard
reached its last page with 16 buffers in ashmem, and both checked screenshots
were correct. Skipped Wi-Fi in that run. Long use is not tested.

## Wi-Fi auto-connect

The phone never joined a saved network by itself. bcmdhd reported every scan
result with a timestamp of 0, and Android 7 ignores results that are not newer
than the start of the scan. The driver now reports the time since boot. It is
in boot.img.

Tested with a temporary wpa_supplicant that reported a fixed non-zero time: the
phone joined when Wi-Fi was turned on, and again after the link was dropped with
the screen off. With the original file it did not join. The driver change itself
is not yet tested. Android does not auto-join 2.4 GHz networks below -85 dBm.

## Storage permission

An app that was granted storage access while running still got "Permission
denied". vold remounts storage inside the running app, which needs
/proc/<pid>/ns/mnt and setns() for mount namespaces. The 3.0 kernel had
neither, and logcat showed "vold: Failed to readlink". The kernel now has both.
It is in boot.img.

Not yet built or tested. To test, install an app that asks for storage access,
allow it, and save a file without reopening the app. Then deny the permission
in Settings and allow it again.

## Modem crashes and network type

The phone can reboot while idle. This is not a kernel panic: the external LTE
modem reports a fatal error and mdm.c then restarts the phone ("MDM FATAL!").
/proc/last_kmsg ends with the modem's own message, the same one each time:

    [Q6FW] MODEM_FW_VOYAGER.20.12.15.05 (mpi_taskq.cc:00502) Task queue at add

The fault is inside the modem firmware, which only HTC could fix. Recorded
crashes came 182, 224, 264 and 917 seconds after boot. The last one came after
LTE was allowed again, while the phone was going in and out of sleep.

LTE is the suspect, not a proven cause. No crash was seen while the phone was
kept on 3G, and crashes returned once LTE was allowed. But the phone also stayed
up for 15 minutes on LTE, plugged in and so unable to sleep.

LTE is therefore disabled. config_radio_access_family lists only GSM and WCDMA,
so Android turns any request for LTE into 3G preferred, including a setting
saved by an earlier build. config_enabled_lte is false, so the menu offers only
3G and 2G. To allow LTE again, add "|LTE" to the first and set the second to
true.

Tested with the radio types patched into a temporary framework-res.apk: with LTE
still selected, the phone moved from LTE to HSDPA, and a direct request for mode
9 reached the modem as mode 0. If the crash also happens on 3G, LTE is not the
cause.

## Camera and ART follow-up

The camera adapter maps HTC's 36-byte singleton allocation to a borrowed
Nougat SensorManager. The build redirects one undefined symbol in a generated
copy of libcameraface.so so the old pointer cannot reach libgui directly.
The input digest restricts this conversion to the pinned HTC library.
The original vendor source stays unchanged. All five adapter exports matched
the generated ARM library's imports. Loading the HAL and capturing photos
still require testing. The radio client can now create its QMUX socket.
Modem loading was still disabled at that point.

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

## Fourth handset log and post-boot changes

SurfaceFlinger reported 60.96 Hz and finished boot in 32.804 seconds.
The Setup Wizard welcome activity started near the end. The capture stops
before any Setup Wizard crash, system-server failure or kernel reboot.

* Five Settings RenderThreads took SIGSEGV after the linker rejected
  eglsubAndroid.so. Four unwinds reach strlen through egl_cache_t::initialize.
  The updated linker configuration requests eglsubAndroid.so, q3dtools
  and the A2xx shader compiler as dependencies of GLESv2. Zygote already
  preloads GLESv2 on this build. The goal is to resolve the legacy
  libraries before apps specialize, keeping the existing linker checks.
  This makes more old driver code resident in Zygote. If GLESv2 cannot
  load, collect the first linker error from Zygote.
* Each Settings start also failed to import a PMEM region. Subtracting
  offset 6270976 from mapping length 7598080 gives 1327104 bytes, exactly
  the 576 x 576 x 4 atlas in this log. HTC pmem_mmap rejects repeated
  submaps. config.disable_atlas disables the shared texture cache while
  retaining hardware rendering. This may raise per-app texture usage.
* Bluetooth aborted three times in alarm_new_internal when timer_create
  rejected clock 9. HTC omits alarmtimer.o. The built-in cm-14.1 fallback
  uses CLOCK_BOOTTIME (7), registered in kernel/posix-timers.c. Long
  Bluetooth timers may run late during suspend. Test pairing, audio and
  reconnect after screen-off separately.
* Host checks exercised the Lineage linker matching code with the expanded
  device list, including the nested Adreno shim. Both Bluetooth alarm
  variants compiled to ARM objects and selected 7 with the device header
  and 9 without. Synthetic files tested stale-linker and property rejection.
  The capture script was tested with simulated ADB output. These tests
  cannot establish app rendering, real Bluetooth operation or reboot cause.

For a new test, check for the absence of the text-relocation **errors**
from app RenderThread, PMEM register failures and timer_create failures.
Warnings for already loaded libraries are expected. If the device freezes,
capture-restart.py can show whether Android processes restart while kernel
uptime continues. If uptime resets, save /proc/last_kmsg from recovery if
available. An ADB disconnect alone cannot establish a kernel reboot.

## Modem bring-up

Tested by hand on a Bell Raider (BM___001) with root adb, before the changes
here were built:

* The phone's /proc/emmc names p19 radio_config, p20 mdm9k_config, p25 and p26
  modem_st1/2, p27 and p28 mdm_efs1/2. These match the paths in qcks.
* `qcks l` started about 9 to 11 seconds after boot uploads all images and
  exits with 0 at about 23 seconds. Started minutes later, the modem never
  answered. The baseband version and IMEI could then be read.
* Without rmt_storage the modem stalls on an EFS write and RADIO_POWER hangs.
  With it, serving copies of the partitions, RADIO_POWER completes and the
  RIL reports a SIM status change.
* netmgrd starts before the modem and waits for it. Its libraries need the
  text relocation exception, and qmuxd has to be allowed to set
  ril.qcril.qmuxd.init.state, which netmgrd polls.

The RIL library registers as version 6 but differs from Android 7 in ways
that libril/ handles. Sizes were read from the library's code.

| Data | HTC | Stock hardware/ril in this tree |
|---|---|---|
| Radio on | 13 | 10, higher values drop the connection |
| SIM status | 280 bytes | 440 bytes, with Samsung retry counters |
| Signal strength | 56 bytes, two extra words before LTE | 48 bytes for version 6 |
| Data call list entry | 28 bytes, no interface name | 36 bytes |

On the build made from a6a0fa9 the SIM is detected, the phone registers on
Bell (302610, HSDPA), and the baseband version and IMEI are shown. Mobile
data failed: netmgrd aborted about 30 seconds after boot because SELinux
denied its NETLINK_GENERIC socket, which Linux 3.0 checks as netlink_socket.
Without netmgrd, SETUP_DATA_CALL takes about 160 seconds and then fails with
cause 33, which looks like a plan or APN problem but was not one here.

With SELinux permissive while data connected, netmgrd stayed up in its own
domain and pda.bell.ca passed DNS, HTTP and HTTPS over HSDPA. Turning
mobile data off and on reconnected in about 7 seconds. The only denials that
mattered were netlink_socket and packet_socket. Both are allowed since
3d8a14b, and data works on that build with SELinux enforcing. The phone
starts on 3G and moves to LTE after a few minutes.

The SIM reads as absent until the modem has loaded. Android took its arrival
for a SIM swap and asked for a restart. config_hotswapCapable now turns that
prompt off, for real SIM swaps too. This is not yet tested in a build.

Do not restart netmgrd or ril-daemon by hand when testing data. The modem
firmware crashed once right after that, and the kernel then reboots.

Not tested: calls, SMS, MMS and call audio.

After flashing boot and system from the same build, collect:

```bash
adb shell 'getprop | grep -E "init.svc.(rmt|holiday_mdm|netmgrd|qmuxd|ril)|gsm.(version.baseband|sim.state)"'
adb shell 'dmesg | grep -E "avc.*holiday|avc.*rild"'
adb logcat -b radio -d
```

Radio logs contain the IMEI and SIM identifiers. Remove them before sharing.
