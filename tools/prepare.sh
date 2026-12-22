#!/usr/bin/env bash
# Run from a LineageOS 14.1 source root after syncing holiday.xml.
set -euo pipefail
device=device/htc/holiday
kernel=kernel/htc/msm8660
patch="$PWD/$device/kernel/holiday.patch"
test -f "$patch" && test -f "$kernel/arch/arm/configs/holiday_defconfig" || {
    echo 'Expected the device tree and synced HTC kernel under this source root.' >&2
    exit 1
}
cd "$kernel"
if git apply --reverse --check "$patch" 2>/dev/null; then
    echo 'Holiday kernel already prepared.'
else
    git apply --check "$patch"
    git apply "$patch"
    echo 'Applied Holiday kernel changes.'
fi
