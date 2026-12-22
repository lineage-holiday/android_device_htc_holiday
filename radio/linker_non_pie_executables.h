#pragma once
// Only the named HTC ICS tools on the read-only system partition.
const char* linker_non_pie_executables[] = {
    "/system/bin/qmuxd", "/system/bin/netmgrd",
    "/system/bin/qcks", "/system/bin/ks",
};
