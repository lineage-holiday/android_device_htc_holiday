#!/usr/bin/env bash
# Run from the host. Read selected public device metadata only.
set -eu
command -v adb >/dev/null || { echo "Install Android platform-tools first." >&2; exit 1; }
adb get-state >/dev/null
adb shell '
for key in ro.product.device ro.hardware ro.build.version.release ro.build.version.incremental sys.boot_completed init.svc.zygote init.svc.surfaceflinger init.svc.audioserver init.svc.ril-daemon init.svc.qmuxd init.svc.netmgrd init.svc.holiday_mdm; do
    echo "$key=$(getprop "$key")"
done
echo "Running kernel and primary display"
uname -r
cat /proc/uptime
for attr in name virtual_size bits_per_pixel stride pan; do
    path=/sys/class/graphics/fb0/$attr
    if [ -r "$path" ]; then echo "$attr=$(cat "$path")"; fi
done
echo "eMMC partition sizes in 512-byte sectors"
for part in /sys/block/mmcblk0/mmcblk0p*; do
    if [ -r "$part/size" ]; then echo "${part##*/} $(cat "$part/size")"; fi
done
if [ -r /proc/emmc ]; then cat /proc/emmc; fi
echo "Device nodes and ALSA cards"
ls -ld /dev/graphics/fb0 /dev/kgsl* /dev/genlock /dev/pmem* /dev/snd/* /dev/oncrpc /dev/mdm /dev/smd* /dev/qmi*
if [ -r /proc/asound/cards ]; then cat /proc/asound/cards; fi
echo "Firmware mount points"
while read src dst fs opts rest; do
    case "$dst" in /firmware*) echo "$src $dst $fs ${opts%%,*}";; esac
done < /proc/mounts
'
# Include only relevant startup diagnostics, excluding full logs and identifiers.
adb logcat -b all -d -v threadtime | grep -E "refresh rate =|Unsupported Holiday framebuffer|FBIOPAN_DISPLAY|FBIOPUT_VSCREENINFO|Fatal signal .*[(](DispSync|VSyncThread|surfaceflinger)[)]|FramebufferSurface.*failed to allocate|Failed to find expected EI_CLASS" || true
