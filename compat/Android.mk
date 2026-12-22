LOCAL_PATH := $(call my-dir)
include $(CLEAR_VARS)
LOCAL_MODULE := libholiday_camera
LOCAL_SRC_FILES := CameraKeys.cpp MemoryBase.cpp MemoryHeapPmem.cpp VectorImpl.cpp
LOCAL_C_INCLUDES := $(LOCAL_PATH) $(LOCAL_PATH)/../display/include
LOCAL_CFLAGS := -DHAVE_ANDROID_OS
LOCAL_SHARED_LIBRARIES := libbinder libutils liblog libcamera_client
LOCAL_CPPFLAGS += -include atomic
include $(BUILD_SHARED_LIBRARY)

include $(CLEAR_VARS)
LOCAL_MODULE := libholiday_vectors
LOCAL_SRC_FILES := VectorImpl.cpp
LOCAL_CPPFLAGS += -include atomic
include $(BUILD_SHARED_LIBRARY)
