#!/usr/bin/env bash
# Run from a LineageOS 14.1 source root after syncing holiday.xml.
set -euo pipefail
device=device/htc/holiday
kernel=kernel/htc/msm8660
patches="$PWD/$device/kernel"
test -f "$patches/holiday.patch" && test -f "$kernel/arch/arm/configs/holiday_defconfig" || {
    echo 'Expected the device tree and synced HTC kernel under this source root.' >&2
    exit 1
}
cd "$kernel"
for patch in "$patches/holiday.patch" "$patches/holiday-debuggerd.patch"; do
    if git apply --reverse --check "$patch" 2>/dev/null; then
        echo "Already applied ${patch##*/}"
    else
        git apply --check "$patch"
        git apply "$patch"
        echo "Applied ${patch##*/}"
    fi
done
