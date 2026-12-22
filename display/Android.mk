LOCAL_PATH := $(call my-dir)
holiday_display_headers := $(addprefix $(LOCAL_PATH)/,include libgenlock libgralloc libqdutils)
holiday_display_flags := -DNO_HW_VSYNC -Wno-unused-parameter -Wno-missing-field-initializers -Wno-unused-variable

include $(CLEAR_VARS)
LOCAL_MODULE := libgenlock
LOCAL_SRC_FILES := libgenlock/genlock.cpp
LOCAL_C_INCLUDES := $(holiday_display_headers)
LOCAL_SHARED_LIBRARIES := liblog libcutils
LOCAL_CFLAGS := $(holiday_display_flags)
LOCAL_CPPFLAGS += -include atomic
include $(BUILD_SHARED_LIBRARY)

include $(CLEAR_VARS)
LOCAL_MODULE := libmemalloc
LOCAL_SRC_FILES := libgralloc/alloc_controller.cpp libgralloc/ashmemalloc.cpp \
    libgralloc/pmemalloc.cpp libgralloc/pmem_bestfit_alloc.cpp libqdutils/mdp_version.cpp
LOCAL_C_INCLUDES := $(holiday_display_headers)
LOCAL_SHARED_LIBRARIES := liblog libcutils libutils libhardware libgenlock
LOCAL_CFLAGS := $(holiday_display_flags)
LOCAL_CPPFLAGS += -include atomic
include $(BUILD_SHARED_LIBRARY)

include $(CLEAR_VARS)
LOCAL_MODULE := gralloc.msm8660
LOCAL_MODULE_RELATIVE_PATH := hw
LOCAL_SRC_FILES := libgralloc/gpu.cpp libgralloc/gralloc.cpp libgralloc/mapper.cpp libgralloc/framebuffer.cpp
LOCAL_C_INCLUDES := $(holiday_display_headers)
LOCAL_SHARED_LIBRARIES := liblog libcutils libutils libhardware libgenlock libmemalloc libGLESv1_CM libdl
LOCAL_CFLAGS := $(holiday_display_flags)
LOCAL_CPPFLAGS += -include atomic
include $(BUILD_SHARED_LIBRARY)
