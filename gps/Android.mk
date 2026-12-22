LOCAL_PATH := $(call my-dir)
holiday_gps_headers := $(addprefix $(LOCAL_PATH)/,api/inc api/inc-50000 rpc engine api)
holiday_gps_flags := -fno-short-enums -DADD_XDR_FLOAT -DADD_XDR_BOOL -DRPC_OFFSET=0 \
    -DAMSS_VERSION=50000 -DLIBLOC_USE_GPS_PRIVACY_LOCK=1 -Wno-unused-parameter

include $(CLEAR_VARS)
LOCAL_MODULE := libholiday_loc_rpc
LOCAL_SRC_FILES := api/gen-50000/loc_api_clnt.c api/gen-50000/loc_api_cb_xdr.c \
    api/gen-50000/loc_api_common_xdr.c api/gen-50000/loc_api_cb_svc.c \
    api/gen-50000/loc_api_xdr.c api/gen-50000/loc_api_fixup.c \
    api/gen-50000/loc_api_rpc_glue.c api/src/loc_apicb_appinit.c api/src/loc_api_sync_call.c
LOCAL_C_INCLUDES := $(holiday_gps_headers)
LOCAL_CFLAGS := $(holiday_gps_flags) -include loc_api_common.h
include $(BUILD_STATIC_LIBRARY)

include $(CLEAR_VARS)
LOCAL_MODULE := gps.holiday
LOCAL_MODULE_RELATIVE_PATH := hw
LOCAL_SRC_FILES := rpc/xdr.c rpc/rpc.c rpc/svc.c rpc/clnt.c rpc/ops.c rpc/svc_clnt_common.c \
    engine/loc_eng.cpp engine/loc_eng_ioctl.cpp engine/loc_eng_xtra.cpp engine/loc_eng_ni.cpp \
    engine/loc_eng_log.cpp engine/loc_eng_cfg.cpp engine/gps.c
LOCAL_C_INCLUDES := $(holiday_gps_headers) hardware/libhardware_legacy/include
LOCAL_CFLAGS := $(holiday_gps_flags)
LOCAL_WHOLE_STATIC_LIBRARIES := libholiday_loc_rpc
LOCAL_SHARED_LIBRARIES := liblog libcutils libutils libpower libm
LOCAL_CPPFLAGS += -include atomic
include $(BUILD_SHARED_LIBRARY)
