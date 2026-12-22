LOCAL_PATH := $(call my-dir)
# qcks uses absolute /vendor/firmware paths. Keep /vendor as Nougat's
# normal symlink and stage the HTC aliases alongside other vendor files.
include $(CLEAR_VARS)
LOCAL_MODULE := holiday_firmware_links
LOCAL_MODULE_CLASS := ETC
LOCAL_MODULE_PATH := $(TARGET_OUT_VENDOR)/firmware
LOCAL_MODULE_STEM := holiday.txt
LOCAL_SRC_FILES := holiday.txt
holiday_mdm_files := amss.mbn dsp1.mbn dsp2.mbn dbl.mbn osbl.mbn efs1.mbn efs2.mbn htcssmem.mbn
LOCAL_POST_INSTALL_CMD := ln -sfn /firmware/mdm $(LOCAL_MODULE_PATH)/misc_mdm $(foreach f,$(holiday_mdm_files),; ln -sfn /firmware/mdm/image/$(f) $(LOCAL_MODULE_PATH)/$(f))
include $(BUILD_PREBUILT)
