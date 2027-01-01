$(call inherit-product, $(SRC_TARGET_DIR)/product/full_base_telephony.mk)
$(call inherit-product, device/htc/holiday/device.mk)
# The system partition is just under 1 GiB, so use the small package set.
$(call inherit-product, vendor/cm/config/common_mini_phone.mk)

PRODUCT_NAME := lineage_holiday
PRODUCT_DEVICE := holiday
PRODUCT_BRAND := htc
PRODUCT_MANUFACTURER := HTC
PRODUCT_MODEL := HTC Raider 4G
PRODUCT_RELEASE_NAME := holiday

# Stock build fingerprints
PRODUCT_BUILD_PROP_OVERRIDES += \
    BUILD_FINGERPRINT="bm/htc_holiday/holiday:4.0.3/IML74K/359369.2:user/release-keys" \
    PRIVATE_BUILD_DESC="3.38.666.2 CL359369 release-keys"
