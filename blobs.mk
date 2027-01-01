# Use only the Holiday subtree. Skip obsolete JB link intermediates and tools.
holiday_vendor := vendor/htc/holiday/proprietary
holiday_files := $(shell cat device/htc/holiday/proprietary-files.txt)
PRODUCT_COPY_FILES += $(foreach f,$(filter-out lib/libcameraface.so lib/liboemcamera.so,$(holiday_files)),$(holiday_vendor)/$(f):system/$(f)) \
    $(holiday_vendor)/etc/firmware/fw_bcm4330_b1.bin:system/etc/firmware/fw_bcmdhd.bin \
    $(holiday_vendor)/etc/firmware/fw_bcm4330_apsta_b1.bin:system/etc/firmware/fw_bcmdhd_apsta.bin \
    $(holiday_vendor)/etc/firmware/fw_bcm4330_p2p_b1.bin:system/etc/firmware/fw_bcmdhd_p2p.bin
