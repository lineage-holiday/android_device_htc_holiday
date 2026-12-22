$(call inherit-product, $(SRC_TARGET_DIR)/product/full_base_telephony.mk)
$(call inherit-product, device/htc/holiday/device.mk)
# Holiday has an 800 MiB system partition.
$(call inherit-product, vendor/cm/config/common_mini_phone.mk)

PRODUCT_NAME := lineage_holiday
PRODUCT_DEVICE := holiday
PRODUCT_BRAND := htc
PRODUCT_MANUFACTURER := HTC
PRODUCT_MODEL := HTC Raider 4G
PRODUCT_RELEASE_NAME := holiday
