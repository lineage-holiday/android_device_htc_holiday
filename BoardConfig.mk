# Copyright (C) 2014 The CyanogenMod Project
# Copyright (C) 2017 The LineageOS Project
#
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
#      http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.

# Based on the Samsung Celox MSM8660 tree, with HTC's PMEM kernel and boot layout.
TARGET_ARCH := arm
TARGET_ARCH_VARIANT := armv7-a-neon
TARGET_CPU_VARIANT := scorpion
TARGET_CPU_ABI := armeabi-v7a
TARGET_CPU_ABI2 := armeabi
TARGET_CPU_SMP := true
TARGET_BOARD_PLATFORM := msm8660
TARGET_BOARD_PLATFORM_GPU := qcom-adreno200
BOARD_VENDOR := htc
TARGET_NO_BOOTLOADER := true
TARGET_BOOTLOADER_BOARD_NAME := holiday
TARGET_OTA_ASSERT_DEVICE := holiday

TARGET_KERNEL_SOURCE := kernel/htc/msm8660
TARGET_KERNEL_CONFIG := holiday_lineage_defconfig
TARGET_KERNEL_CROSS_COMPILE_PREFIX := arm-linux-androideabi-
BOARD_KERNEL_BASE := 0x48000000
BOARD_KERNEL_PAGESIZE := 2048
BOARD_MKBOOTIMG_ARGS := --ramdisk_offset 0x01000000
BOARD_KERNEL_CMDLINE := console=ttyHSL0 androidboot.hardware=holiday no_console_suspend=1
POLICYVERS := 30

TARGET_USERIMAGES_USE_EXT4 := true
BOARD_FLASH_BLOCK_SIZE := 131072
BOARD_BOOTIMAGE_PARTITION_SIZE := 16777216
BOARD_RECOVERYIMAGE_PARTITION_SIZE := 16776192
# p29 reports 2097151 sectors of 512 bytes. Round down to 8191 flash blocks.
BOARD_SYSTEMIMAGE_PARTITION_SIZE := 1073610752
# Do not generate userdata or cache images from unverified sizes.
BOARD_HAS_NO_MISC_PARTITION := true
BOARD_HAS_NO_SELECT_BUTTON := true
BOARD_SUPPRESS_EMMC_WIPE := true
TARGET_RECOVERY_FSTAB := device/htc/holiday/rootdir/fstab.holiday
TARGET_RECOVERY_PIXEL_FORMAT := "RGBX_8888"
RECOVERY_GRAPHICS_USE_LINELENGTH := true
RECOVERY_SDCARD_ON_DATA := true

MALLOC_SVELTE := true
BOARD_USES_LEGACY_MMAP := true
TARGET_NEEDS_PLATFORM_TEXT_RELOCATIONS := true
TARGET_HAS_LEGACY_CAMERA_HAL1 := true
TARGET_NO_ADAPTIVE_PLAYBACK := true
TARGET_NO_INITLOGO := true
TARGET_PROVIDES_LIBLIGHTS := true
# Nougat subtracts one to set the acquired count. Leave two of the
# three physical pages for the producer and async queue.
NUM_FRAMEBUFFER_SURFACE_BUFFERS := 2
BOARD_EGL_WORKAROUND_BUG_10194508 := true
TARGET_USE_PAN_DISPLAY := true
USE_OPENGL_RENDERER := true
# The shared libril uses Samsung's struct layouts. See libril/Android.mk.
BOARD_PROVIDES_LIBRIL := true
BOARD_HAVE_BLUETOOTH := true
BOARD_HAVE_BLUETOOTH_BCM := true
BOARD_BLUETOOTH_BDROID_BUILDCFG_INCLUDE_DIR := device/htc/holiday/bluetooth

# Android init must use init_module(2) on Linux 3.0.
KERNEL_HAS_FINIT_MODULE := false
# bcmdhd.ko only loads on the exact kernel build it came from (vermagic holds
# the kernel git hash). Ship it in the boot ramdisk so the two cannot diverge.
NEED_KERNEL_MODULE_ROOT := true
BOARD_WLAN_DEVICE := bcmdhd
BOARD_HOSTAPD_DRIVER := NL80211
BOARD_WPA_SUPPLICANT_DRIVER := NL80211
BOARD_HOSTAPD_PRIVATE_LIB := lib_driver_cmd_bcmdhd
BOARD_WPA_SUPPLICANT_PRIVATE_LIB := lib_driver_cmd_bcmdhd
WPA_SUPPLICANT_VERSION := VER_0_8_X
WIFI_DRIVER_FW_PATH_PARAM := "/sys/module/bcmdhd/parameters/firmware_path"
WIFI_DRIVER_FW_PATH_STA := "/system/etc/firmware/fw_bcmdhd.bin"
WIFI_DRIVER_FW_PATH_AP := "/system/etc/firmware/fw_bcmdhd_apsta.bin"
WIFI_DRIVER_FW_PATH_P2P := "/system/etc/firmware/fw_bcmdhd_p2p.bin"
BOARD_CUSTOM_BT_CONFIG := device/htc/holiday/configs/bt.txt
BOARD_SEPOLICY_DIRS += device/htc/holiday/sepolicy

# Linux 3.0 requests split PIL images via ueventd's /firmware/image search path.
BOARD_ROOT_EXTRA_FOLDERS += firmware/adsp firmware/modem firmware/mdm firmware/image
holiday_q6 := q6.mdt $(addprefix q6.b,00 01 02 03 04 05 06 07)
holiday_modem := modem.mdt $(addprefix modem.b,00 01 02 03 04 05 06 07 08 09 10)
BOARD_ROOT_EXTRA_SYMLINKS += $(foreach f,$(holiday_q6),/firmware/adsp/$(f):firmware/image/$(f))
BOARD_ROOT_EXTRA_SYMLINKS += $(foreach f,$(holiday_modem),/firmware/modem/$(f):firmware/image/$(f))
LINKER_NON_PIE_EXECUTABLES_HEADER_DIR := device/htc/holiday/radio
# Keep the existing per-library ABI shims. Load the three Adreno helpers
# with GLESv2 during Zygote's existing GL preload so app RenderThreads can
# reuse them without doing new text relocations after the target SDK changes.
holiday_gles2 := /system/lib/egl/libGLESv2_adreno200.so
LINKER_FORCED_SHIM_LIBS := /system/lib/hw/camera.default.so|libholiday_camera.so
LINKER_FORCED_SHIM_LIBS := $(LINKER_FORCED_SHIM_LIBS):/system/lib/hw/sensors.holiday.so|libholiday_vectors.so
LINKER_FORCED_SHIM_LIBS := $(LINKER_FORCED_SHIM_LIBS):/system/lib/egl/eglsubAndroid.so|libholiday_adreno.so
LINKER_FORCED_SHIM_LIBS := $(LINKER_FORCED_SHIM_LIBS):/system/lib/libcameraface.so|libholiday_camera_sensors.so
LINKER_FORCED_SHIM_LIBS := $(LINKER_FORCED_SHIM_LIBS):$(holiday_gles2)|/system/lib/egl/eglsubAndroid.so
LINKER_FORCED_SHIM_LIBS := $(LINKER_FORCED_SHIM_LIBS):$(holiday_gles2)|/system/lib/egl/libq3dtools_adreno200.so
LINKER_FORCED_SHIM_LIBS := $(LINKER_FORCED_SHIM_LIBS):$(holiday_gles2)|/system/lib/libsc-a2xx.so

# Avoid concurrent boot image generation during zygote restart loops.
ifeq ($(HOST_OS),linux)
WITH_DEXPREOPT := true
WITH_DEXPREOPT_PIC := true
WITH_DEXPREOPT_BOOT_IMG_ONLY := true
endif
