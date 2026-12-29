// SPDX-License-Identifier: Apache-2.0
#include <errno.h>
#include <string.h>

// The Holiday eglsubAndroid.so GetScreenInfo call at 0x163e passes sp+20.
// It reads float DPI values at sp+72 and sp+76 on success. Its legacy
// DisplayInfo includes PixelFormatInfo, unlike the Nougat structure.
// Avoid calling back into SurfaceFlinger during its own EGL initialization.
int holiday_display_info(int display, void *info)
    __asm__("_ZN7android21SurfaceComposerClient14getDisplayInfoEiPNS_11DisplayInfoE");

int holiday_display_info(int display, void *info) {
    if (display != 0 || !info) return -EINVAL;
    // Approximate both axes using the product's configured density.
    const float dpi[2] = {240.0f, 240.0f};
    memcpy((unsigned char *)info + 52, dpi, sizeof(dpi));
    return 0;
}
