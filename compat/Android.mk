LOCAL_PATH := $(call my-dir)
include $(CLEAR_VARS)
LOCAL_MODULE := libholiday_camera
LOCAL_SRC_FILES := CameraKeys.cpp MemoryBase.cpp MemoryHeapPmem.cpp VectorImpl.cpp
LOCAL_C_INCLUDES := $(LOCAL_PATH) $(LOCAL_PATH)/../display/include
LOCAL_CFLAGS := -DHAVE_ANDROID_OS
LOCAL_SHARED_LIBRARIES := libbinder libutils liblog libcamera_client
# HTC libcamerapp still names the former client library in DT_NEEDED.
# It imports no SurfaceControl or SurfaceComposerClient methods.
LOCAL_REQUIRED_MODULES := libgui
LOCAL_POST_INSTALL_CMD := ln -sfn libgui.so $(TARGET_OUT_SHARED_LIBRARIES)/libsurfaceflinger_client.so
LOCAL_CPPFLAGS += -include atomic
include $(BUILD_SHARED_LIBRARY)

include $(CLEAR_VARS)
LOCAL_MODULE := libholiday_vectors
LOCAL_SRC_FILES := VectorImpl.cpp
LOCAL_CFLAGS := -DHOLIDAY_FORWARD_DO_COMPARE
LOCAL_CPPFLAGS += -include atomic
include $(BUILD_SHARED_LIBRARY)

include $(CLEAR_VARS)
LOCAL_MODULE := libholiday_adreno
LOCAL_SRC_FILES := AdrenoDisplay.c
include $(BUILD_SHARED_LIBRARY)

include $(CLEAR_VARS)
LOCAL_MODULE := libholiday_camera_sensors
LOCAL_SRC_FILES := CameraSensors.cpp
LOCAL_CPPFLAGS := -include atomic
LOCAL_SHARED_LIBRARIES := libgui libutils libbinder
include $(BUILD_SHARED_LIBRARY)

include $(CLEAR_VARS)
LOCAL_MODULE := libcameraface
LOCAL_MODULE_CLASS := SHARED_LIBRARIES
LOCAL_MODULE_SUFFIX := .so
LOCAL_STRIP_MODULE := false
LOCAL_REQUIRED_MODULES := libholiday_camera_sensors
LOCAL_PREBUILT_MODULE_FILE := $(call local-generated-sources-dir)/libcameraface.so
holiday_camera_script := $(LOCAL_PATH)/camera-import.py
$(LOCAL_PREBUILT_MODULE_FILE): vendor/htc/holiday/proprietary/lib/libcameraface.so $(holiday_camera_script)
	@mkdir -p $(dir $@)
	$(hide) python3 $(holiday_camera_script) $< $@
include $(BUILD_PREBUILT)

include $(CLEAR_VARS)
LOCAL_MODULE := liboemcamera
LOCAL_MODULE_CLASS := SHARED_LIBRARIES
LOCAL_MODULE_SUFFIX := .so
LOCAL_STRIP_MODULE := false
LOCAL_PREBUILT_MODULE_FILE := $(call local-generated-sources-dir)/liboemcamera.so
holiday_oemcamera_script := $(LOCAL_PATH)/oemcamera-import.py
$(LOCAL_PREBUILT_MODULE_FILE): vendor/htc/holiday/proprietary/lib/liboemcamera.so $(holiday_oemcamera_script)
	@mkdir -p $(dir $@)
	$(hide) python3 $(holiday_oemcamera_script) $< $@
include $(BUILD_PREBUILT)
