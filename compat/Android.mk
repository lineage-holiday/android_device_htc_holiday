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
LOCAL_CPPFLAGS += -include atomic
include $(BUILD_SHARED_LIBRARY)

include $(CLEAR_VARS)
LOCAL_MODULE := libholiday_adreno
LOCAL_SRC_FILES := AdrenoDisplay.c
include $(BUILD_SHARED_LIBRARY)
