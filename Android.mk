ifeq ($(TARGET_DEVICE),holiday)
HOLIDAY_PATH := $(call my-dir)
include $(HOLIDAY_PATH)/liblights/Android.mk
include $(HOLIDAY_PATH)/display/Android.mk
include $(HOLIDAY_PATH)/audio/Android.mk
include $(HOLIDAY_PATH)/gps/Android.mk
include $(HOLIDAY_PATH)/compat/Android.mk
include $(HOLIDAY_PATH)/radio/Android.mk
endif
