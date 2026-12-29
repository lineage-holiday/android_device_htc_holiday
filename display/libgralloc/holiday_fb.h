// SPDX-License-Identifier: Apache-2.0
#pragma once
#include <linux/fb.h>
#include <stdint.h>

namespace holiday {
// Both mipi_{orise,novatek}_cmd_qhd_pt.c set lcd.refx100 = 6096.
// HTC msm_fb does not export a refresh rate in fb_var_screeninfo.
constexpr float kPanelHz = 6096.0f / 100.0f;
constexpr uint32_t kPages = 3;

inline bool validMode(const fb_var_screeninfo& v, const fb_fix_screeninfo& f) {
    // board-holiday.c reserves three 32-pixel-aligned RGBA pages.
    // The primary MDP_RGBA_8888 mode uses 0/8/16 for R/G/B.
    return v.xres == 540 && v.yres == 960 && v.bits_per_pixel == 32 &&
           v.red.offset == 0 && v.green.offset == 8 && v.blue.offset == 16 &&
           v.xres_virtual == 544 && f.line_length == 544 * 4 &&
           v.yres_virtual >= v.yres * kPages &&
           f.smem_len >= f.line_length * v.yres * kPages &&
           f.ypanstep && v.yres % f.ypanstep == 0;
}

// Only accept complete pages of the validated framebuffer.
inline bool pageOffset(const fb_var_screeninfo& v, const fb_fix_screeninfo& f,
                       uint32_t offset, uint32_t* y) {
    const uint32_t bytes = f.line_length * v.yres;
    if (!bytes || offset % bytes || offset / bytes >= kPages) return false;
    *y = (offset / bytes) * v.yres;
    return true;
}
}
