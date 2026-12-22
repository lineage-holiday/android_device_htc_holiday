/* SPDX-License-Identifier: Apache-2.0 */
#pragma once
#include <dlfcn.h>

/* The legacy acoustic library loads HTC's ADIE, amp and DSP tables. */
static pthread_once_t initialized = PTHREAD_ONCE_INIT;
static void load_calibration(void) {
    void *lib = dlopen("libhtc_acoustic.so", RTLD_NOW | RTLD_LOCAL);
    if (!lib) {
        ALOGE("Acoustic library unavailable: %s", dlerror());
        return;
    }
    const char *names[] = {"set_acoustic_parameters", "set_tpa2051_parameters",
                           "set_aic3254_parameters"};
    for (unsigned i = 0; i < sizeof(names)/sizeof(names[0]); ++i) {
        int (*init)(void) = (int (*)(void))dlsym(lib, names[i]);
        if (!init || init() < 0) ALOGW("Calibration failed: %s", names[i]);
    }
}

/* One physical ALSA card. Serialize endpoint reference counts across
 * playback, recording and circuit-switched calls. */
static pthread_mutex_t card_lock = PTHREAD_MUTEX_INITIALIZER;
static int endpoint_users[256];
static struct mixer *voice_card;
static int rx_id, tx_id;
static audio_devices_t output_device = AUDIO_DEVICE_OUT_EARPIECE;
static int voice_level = 3;
static bool mic_muted;

static int device_id(struct mixer *m, struct mixer_ctl *ctl) {
    struct mixer_ctl *count = mixer_get_ctl_by_name(m, "Count");
    if (!count || !ctl) return -1;
    int base = mixer_ctl_get_value(count, 0);
    if (base < 1) return -1;
    for (unsigned i = base; i < mixer_get_num_ctls(m); ++i)
        if (mixer_get_ctl(m, i) == ctl && i - base < 256) return i - base;
    return -1;
}

static int enable_endpoint(struct mixer_ctl *ctl, int id) {
    if (id < 0 || id >= 256) return -EINVAL;
    if (!endpoint_users[id] && mixer_ctl_set_value(ctl, 0, 1) < 0) return -EIO;
    ++endpoint_users[id];
    return 0;
}

static void disable_endpoint(struct mixer_ctl *ctl, int id) {
    if (id >= 0 && id < 256 && endpoint_users[id] && !--endpoint_users[id])
        mixer_ctl_set_value(ctl, 0, 0);
}

static struct mixer_ctl *voice_rx, *voice_tx;
static int set_voice(const char *name, long direction, long value) {
    if (!voice_card) return 0;
    long pair[] = {direction, value};
    struct mixer_ctl *ctl = mixer_get_ctl_by_name(voice_card, name);
    return ctl ? mixer_ctl_set_array(ctl, pair, 2) : -ENODEV;
}

static void end_voice(void) {
    if (!voice_card) return;
    struct mixer_ctl *call = mixer_get_ctl_by_name(voice_card, "Voice Call");
    struct mixer_ctl *route = mixer_get_ctl_by_name(voice_card, "Voice");
    long tuple[] = {rx_id, tx_id, 0};
    if (call) mixer_ctl_set_value(call, 0, 0);
    disable_endpoint(voice_tx, tx_id);
    disable_endpoint(voice_rx, rx_id);
    if (route) mixer_ctl_set_array(route, tuple, 3);
    mixer_close(voice_card);
    voice_card = NULL;
}

static int start_voice(const char *rx, const char *tx) {
    struct mixer *m = mixer_open(0);
    if (!m) return -ENODEV;
    struct mixer_ctl *route = mixer_get_ctl_by_name(m, "Voice");
    struct mixer_ctl *call = mixer_get_ctl_by_name(m, "Voice Call");
    voice_rx = mixer_get_ctl_by_name(m, rx);
    voice_tx = mixer_get_ctl_by_name(m, tx);
    rx_id = device_id(m, voice_rx);
    tx_id = device_id(m, voice_tx);
    long tuple[] = {rx_id, tx_id, 1};
    if (!route || !call || rx_id < 0 || tx_id < 0 ||
        mixer_ctl_set_array(route, tuple, 3) < 0) goto fail;
    if (enable_endpoint(voice_rx, rx_id)) goto unroute;
    if (enable_endpoint(voice_tx, tx_id)) {
        disable_endpoint(voice_rx, rx_id);
        goto unroute;
    }
    voice_card = m;
    if (mixer_ctl_set_value(call, 0, 1) < 0 ||
        set_voice("VoiceMute", 2, mic_muted) < 0 ||
        set_voice("VoiceVolume", 1, voice_level) < 0) {
        end_voice();
        return -EIO;
    }
    return 0;
unroute:
    tuple[2] = 0;
    mixer_ctl_set_array(route, tuple, 3);
fail:
    mixer_close(m);
    return -EIO;
}
