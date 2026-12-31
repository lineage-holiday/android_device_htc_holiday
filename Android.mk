ifeq ($(TARGET_DEVICE),holiday)
HOLIDAY_PATH := $(call my-dir)
include $(HOLIDAY_PATH)/liblights/Android.mk
include $(HOLIDAY_PATH)/display/Android.mk
include $(HOLIDAY_PATH)/audio/Android.mk
include $(HOLIDAY_PATH)/gps/Android.mk
include $(HOLIDAY_PATH)/compat/Android.mk
include $(HOLIDAY_PATH)/radio/Android.mk
include $(HOLIDAY_PATH)/libril/Android.mk

# Building the kernel installs bcmdhd.ko into the root directory. Make sure
# that has happened before the ramdisk is packed.
$(PRODUCT_OUT)/ramdisk.img: $(PRODUCT_OUT)/kernel
endif
