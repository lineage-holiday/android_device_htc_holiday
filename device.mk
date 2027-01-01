LOCAL_PATH := device/htc/holiday
DEVICE_PACKAGE_OVERLAYS += device/htc/holiday/overlay
PRODUCT_AAPT_CONFIG := normal hdpi
PRODUCT_AAPT_PREF_CONFIG := hdpi
TARGET_SCREEN_WIDTH := 540
TARGET_SCREEN_HEIGHT := 960
PRODUCT_PROPERTY_OVERRIDES += \
    ro.sf.lcd_density=240 \
    ro.opengles.version=131072 \
    persist.hwc.mdpcomp.enable=false \
    ro.config.low_ram=true \
    ro.sys.fw.bg_apps_limit=8 \
    wifi.interface=wlan0 \
    ro.bt.bdaddr_path=/sys/module/htc_bdaddress/parameters/bdaddress \
    rild.libpath=/system/lib/libril-qc-qmi-1.so \
    ro.use_data_netmgrd=true \
    persist.data_netmgrd_nint=11 \
    ro.ril.set.mtusize=1410

PRODUCT_PACKAGES += \
    lights.msm8660 gralloc.msm8660 libmemalloc libgenlock gps.holiday libstlport \
    audio.primary.msm8660 audio.a2dp.default audio.usb.default audio.r_submix.default \
    e2fsck wpa_supplicant wpa_supplicant.conf hostapd libwpa_client

PRODUCT_COPY_FILES += \
    $(foreach f,fstab.holiday init.holiday.rc init.holiday.usb.rc ueventd.holiday.rc,$(LOCAL_PATH)/rootdir/$(f):root/$(f)) \
    $(foreach f,$(wildcard $(LOCAL_PATH)/keylayout/*.kl $(LOCAL_PATH)/idc/*.idc),$(f):system/usr/$(patsubst $(LOCAL_PATH)/%,%,$(f))) \
    $(foreach f,$(wildcard $(LOCAL_PATH)/dsp/*.* $(LOCAL_PATH)/dsp/soundimage/*),$(f):system/etc/$(patsubst $(LOCAL_PATH)/dsp/%,%,$(f))) \
    $(LOCAL_PATH)/configs/media_codecs.xml:system/etc/media_codecs.xml \
    $(LOCAL_PATH)/configs/media_profiles.xml:system/etc/media_profiles.xml \
    $(foreach f,audio telephony video_le,frameworks/av/media/libstagefright/data/media_codecs_google_$(f).xml:system/etc/media_codecs_google_$(f).xml)

holiday_features := handheld_core_hardware android.hardware.location.gps android.hardware.wifi android.hardware.bluetooth \
    android.hardware.bluetooth_le \
    android.hardware.usb.accessory \
    android.hardware.telephony.gsm android.hardware.touchscreen.multitouch.distinct \
    android.hardware.sensor.accelerometer android.hardware.sensor.light \
    android.hardware.sensor.proximity android.hardware.sensor.gyroscope android.hardware.sensor.compass
PRODUCT_COPY_FILES += $(foreach f,$(holiday_features),frameworks/native/data/etc/$(f).xml:system/etc/permissions/$(f).xml)

include device/htc/holiday/blobs.mk
$(call inherit-product, frameworks/native/build/phone-xhdpi-1024-dalvik-heap.mk)

PRODUCT_COPY_FILES += device/htc/holiday/configs/audio_policy.conf:system/etc/audio_policy.conf
PRODUCT_PROPERTY_OVERRIDES += camera2.portability.force_api=1 camera.hal1.plain_video=1
PRODUCT_PROPERTY_OVERRIDES += camera.hal1.id_node=/sys/android_camera2/htcwc
# Loading the chip firmware took over 8 seconds, the default limit, on a busy phone.
PRODUCT_PROPERTY_OVERRIDES += bluetooth.enable_timeout_ms=11000
PRODUCT_PACKAGES += tinyplay tinycap tinymix
PRODUCT_PACKAGES += holiday_firmware_links
PRODUCT_COPY_FILES += device/htc/holiday/rootdir/init.holiday.radio.rc:root/init.holiday.radio.rc
PRODUCT_PACKAGES += libholiday_camera libholiday_vectors libholiday_adreno
PRODUCT_PACKAGES += libcameraface liboemcamera libholiday_camera_sensors

# HTC PMEM submaps may only be imported once. The framework atlas is
# shared across multiple app processes, so let HWUI use per-app textures.
PRODUCT_PROPERTY_OVERRIDES += config.disable_atlas=true
