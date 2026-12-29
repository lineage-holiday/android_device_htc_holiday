// SPDX-License-Identifier: Apache-2.0
// Host regression for the Holiday framebuffer values from logcat and msm_fb.
#include "../display/libgralloc/holiday_fb.h"
#include <cassert>
#include <cstdio>
#include <cstring>

int main() {
    fb_var_screeninfo v = {};
    fb_fix_screeninfo f = {};
    v.xres = 540;
    v.yres = 960;
    v.xres_virtual = 544;
    v.yres_virtual = 2880;
    v.bits_per_pixel = 32;
    v.red.offset = 0;
    v.green.offset = 8;
    v.blue.offset = 16;
    memset(v.reserved, 0xff, sizeof(v.reserved));
    f.line_length = 2176;
    f.smem_len = 6266880;
    f.ypanstep = 1;
    assert(holiday::validMode(v, f));
    // HWComposer_hwc1 converts the reported rate to integer nanoseconds.
    const int64_t period = int64_t(1e9 / holiday::kPanelHz);
    // The bad rate exactly matches the first word of the adjacent msmfb ID.
    constexpr uint32_t id = 'm' | ('s' << 8) | ('m' << 16) | ('f' << 24);
    const float badRate = static_cast<float>(id);
    assert(badRate == 1718449024.0f && int64_t(1e9 / badRate) == 0);
    assert(period > 16000000 && period < 17000000);
    for (unsigned i = 0; i < 3; ++i) {
        uint32_t y = 0;
        const uint32_t offset = i * 2088960;
        assert(holiday::pageOffset(v, f, offset, &y));
        assert(y == i * 960 && y + v.yres <= v.yres_virtual);
        assert(y * f.line_length == offset && offset % 4096 == 0);
    }
    uint32_t y = 0;
    assert(!holiday::pageOffset(v, f, 1, &y));
    assert(!holiday::pageOffset(v, f, f.smem_len, &y));
    f.smem_len--;
    assert(!holiday::validMode(v, f));
    f.smem_len++;
    f.ypanstep = 0;
    assert(!holiday::validMode(v, f));
    f.ypanstep = 1;
    v.yres_virtual = 1920;
    assert(!holiday::validMode(v, f));
    v.yres_virtual = 2880;
    f.line_length = 2160;
    assert(!holiday::validMode(v, f));
    printf("Holiday %.2f Hz, %lld ns, three aligned pages and bounds passed\n",
           holiday::kPanelHz, (long long)period);
}
