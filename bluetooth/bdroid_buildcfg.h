// SPDX-License-Identifier: Apache-2.0
#pragma once

// HTC 3.0 has CLOCK_BOOTTIME but no POSIX alarmtimer. Use the cm-14.1
// Bluetooth fallback. Its long timers cannot wake a suspended handset.
#define KERNEL_MISSING_CLOCK_BOOTTIME_ALARM TRUE
