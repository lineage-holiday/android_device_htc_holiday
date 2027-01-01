# Source references

All paths below refer to GitHub. The local manifest pins the external build dependencies.

| Repository | Revision | Use |
|---|---|---|
| [thewizrd/android_device_samsung_celox](https://github.com/thewizrd/android_device_samsung_celox/tree/97ae6683c221bed12ff55f70e3d3773574cb2523) | cm-14.1 | Product structure and board conventions |
| [thewizrd/android_device_samsung_msm8660-common](https://github.com/thewizrd/android_device_samsung_msm8660-common/tree/a7f3f20de46c3e4ae71e212fd4d7e8703784df41) | cm-14.1 | Scorpion and legacy device flags, low-memory tuning, WLAN and compatibility libraries |
| [thewizrd/android_device_samsung_celox-common](https://github.com/thewizrd/android_device_samsung_celox-common/tree/9aba9263ebde00f97e8a92e2d207188bad5688f0) | cm-13.0 | Historical comparison |
| [thewizrd/android_kernel_samsung_msm8660-common](https://github.com/thewizrd/android_kernel_samsung_msm8660-common/tree/cff25daa87a1256eb33756acab028ea805dccd37) | cm-14.1 | SELinux policy 30, access vector cache, ioctl and audit changes adapted to HTC Linux 3.0 |
| [CyanogenMod/android_device_htc_holiday](https://github.com/CyanogenMod/android_device_htc_holiday/tree/c90964c68a8d07899ba7d6c15126434f72e0d040) | jellybean | Board data, partition map, modem services, HTC RIL struct layouts, USB rules, DSP configuration, input and light sensor curves |
| [CyanogenMod/android_device_htc_msm8660-common](https://github.com/CyanogenMod/android_device_htc_msm8660-common/tree/f7f7c671946786ea6df791055a8b7d819fe4215a) | jellybean | Lights implementation reference and HTC platform details |
| [LineageOS/android_hardware_ril](https://github.com/LineageOS/android_hardware_ril/tree/cm-14.1) | cm-14.1 | Base for libril/, without the Samsung header changes in this checkout's hardware/ril |
| [CyanogenMod/android_kernel_htc_msm8660](https://github.com/CyanogenMod/android_kernel_htc_msm8660/tree/6ac6fc4977891fd699b8c611b57466c5e230ba8e) | jellybean | Kernel base, Holiday defconfig, board code and boot offsets |
| [TheMuppets/proprietary_vendor_htc](https://github.com/TheMuppets/proprietary_vendor_htc/tree/05ac51a9de1a5ea01195a57714f8ca64ee2ef0f7/holiday) | jellybean | External Holiday binary inputs |
| [LineageOS/android_external_stlport](https://github.com/LineageOS/android_external_stlport/tree/984b843229e8993571b5d10dad05ec9eae27e129) | cm-14.1 | STLport required by legacy Adreno libraries |
| [LineageOS/android](https://github.com/LineageOS/android/tree/cm-14.1) | cm-14.1 | Platform, build system and default HAL sources |
| [CyanogenMod/android_hardware_qcom_display](https://github.com/CyanogenMod/android_hardware_qcom_display/tree/bc1570191688a9778f94ae05b9df593cd2eeadab) | jellybean | PMEM, genlock, gralloc and MDP detection |
| [LineageOS/android_hardware_libhardware](https://github.com/LineageOS/android_hardware_libhardware/tree/cm-14.1/modules/audio) | cm-14.1 | Audio HAL interface skeleton |
| [CyanogenMod/android_hardware_qcom_audio](https://github.com/CyanogenMod/android_hardware_qcom_audio/tree/9090e6c8a170a2bda80db300b9d9a5f84b83ebe2) | jellybean | MSM8660 routing reference alongside HTC kernel msm8x60.c |
| [CyanogenMod/android_hardware_qcom_gps](https://github.com/CyanogenMod/android_hardware_qcom_gps/tree/8786f8689a51f608f6bbf4c4eb011c5a1b16e524) | jellybean | LOC engine and AMSS 50000 RPC |
| [CyanogenMod/android_hardware_msm7k](https://github.com/CyanogenMod/android_hardware_msm7k/tree/23a28d4710713f6783c08dd1863d065446e674d3) | jellybean | ONCRPC transport |
| [CyanogenMod/android_frameworks_native](https://github.com/CyanogenMod/android_frameworks_native/tree/jellybean) | jellybean | Binder MemoryHeapPmem, alongside Celox MemoryBase and VectorImpl |
| [CyanogenMod/android_frameworks_av](https://github.com/CyanogenMod/android_frameworks_av/tree/jellybean/camera) | jellybean | CameraParameters constants and legacy methods |

The kernel includes changes from the Celox kernel under the Linux kernel license.
The kernel source provides the license text in COPYING. The CyanogenMod
lights notice is in liblights/NOTICE. Retain the original copyright notices
and check the relevant redistribution rights before publishing binaries.
