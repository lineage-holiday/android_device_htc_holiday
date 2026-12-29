#!/usr/bin/env python3
"""Sample an authorized ADB handset across a freeze. Only read device state."""
import argparse
import re
import shutil
import subprocess
import time

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--seconds", type=int, default=180)
args = parser.parse_args()
if not shutil.which("adb"):
    parser.error("Install Android platform-tools first")
if args.seconds < 1:
    parser.error("Use a positive sample duration")

# Compare boot IDs locally without writing their values to the report.
sample = r"""
read up rest < /proc/uptime
echo "$up"
cat /proc/sys/kernel/random/boot_id 2>/dev/null || echo unknown
echo "boot_completed=$(getprop sys.boot_completed) sf=$(pidof surfaceflinger) system_server=$(pidof system_server) zygote=$(pidof zygote)"
"""
events = re.compile(r"Fatal signal |FATAL EXCEPTION|>>> .* <<<|Abort message:|"
                    r"#0[0-3] pc |WATCHDOG KILLING|ANR in |Kernel panic|"
                    r"has text relocations|eglSubDriverMap|timer_create_internal|"
                    r"Failed to map buffer|refresh rate =|Boot is finished|"
                    r"System server process .* died|Restarting system|Rebooting")
start = time.monotonic()
previous = None
seen = set()
offline = False


def record(line):
    print("%5.1fs %s" % (time.monotonic() - start, line), flush=True)


def adb(*cmd):
    try:
        result = subprocess.run(["adb", *cmd], stdout=subprocess.PIPE,
                                stderr=subprocess.DEVNULL, timeout=5)
        if result.returncode == 0:
            return result.stdout.decode("utf-8", "replace").splitlines()
    except subprocess.TimeoutExpired:
        pass
    return []


while time.monotonic() - start < args.seconds:
    lines = adb("shell", sample)
    if len(lines) < 3 or not re.fullmatch(r"[0-9]+(?:\.[0-9]+)?", lines[0]):
        if not offline:
            record("ADB unavailable or unresponsive. Retrying.")
        offline = True
        time.sleep(2)
        continue
    up, boot, status = float(lines[0]), lines[1], lines[2]
    if offline:
        record("ADB connected")
    offline = False
    if previous:
        last_up, last_boot = previous
        if up < last_up or ("unknown" not in (boot, last_boot) and boot != last_boot):
            record("New kernel boot detected")
            seen.clear()
    record("uptime=%.2f %s" % (up, status))
    previous = up, boot
    for line in adb("logcat", "-b", "main", "-b", "system", "-b", "crash", "-d",
                    "-v", "threadtime", "-t", "500", "*:W", "SurfaceFlinger:I", "ServiceManager:I"):
        if events.search(line) and line not in seen:
            record(line[:400])
            seen.add(line)
    time.sleep(3)
if previous is None:
    raise SystemExit("No usable ADB samples. Check authorization and device selection.")
