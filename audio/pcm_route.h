/* SPDX-License-Identifier: Apache-2.0 */
#pragma once
#include <tinyalsa/asoundlib.h>
#include <cutils/str_parms.h>
#include <unistd.h>
#include "voice.h"

/* HTC sound/soc/msm_1x/msm8x60-pcm.c fixes both periods at 4800 bytes.
 * Only one PCM substream per direction is exposed by this HAL. */
#define PERIOD_BYTES 4800
#define RATE 48000
struct path {
    pthread_mutex_t lock;
    struct mixer *mixer;
    struct pcm *pcm;
    struct mixer_ctl *endpoint, *route;
    int id;
    audio_devices_t devices;
    bool input;
};

static const char *endpoint_name(const struct path *p) {
    if (p->input)
        return p->devices == AUDIO_DEVICE_IN_WIRED_HEADSET ?
               "headset_mono_tx" : "handset_tx";
    if (p->devices & AUDIO_DEVICE_OUT_WIRED_HEADSET) return "headset_stereo_rx";
    if (p->devices & AUDIO_DEVICE_OUT_WIRED_HEADPHONE) return "nomic_headset_stereo_rx";
    if (p->devices == AUDIO_DEVICE_OUT_EARPIECE) return "handset_rx";
    return "speaker_stereo_rx";
}

static int select_voice(void) {
    struct path rx = {.devices = output_device};
    const char *tx = "handset_tx";
    if (output_device & AUDIO_DEVICE_OUT_WIRED_HEADSET) tx = "headset_mono_tx";
    else if (output_device & AUDIO_DEVICE_OUT_SPEAKER) tx = "speaker_mono_tx";
    return start_voice(endpoint_name(&rx), tx);
}

static void stop_locked(struct path *p) {
    if (p->pcm) {
        long tuple[] = {0, p->id, 0};
        mixer_ctl_set_array(p->route, tuple, 3);
        pcm_close(p->pcm);
        p->pcm = NULL;
        disable_endpoint(p->endpoint, p->id);
    }
    if (p->mixer) mixer_close(p->mixer);
    p->mixer = NULL;
}

static int start_locked(struct path *p) {
    if (p->pcm) return 0;
    struct pcm_config config = {
        .channels = p->input ? 1 : 2, .rate = RATE,
        .period_size = PERIOD_BYTES / (p->input ? 2 : 4),
        .period_count = 2, .format = PCM_FORMAT_S16_LE
    };
    p->mixer = mixer_open(0);
    if (!p->mixer) return -ENODEV;
    p->route = mixer_get_ctl_by_name(p->mixer, p->input ?
                                    "PCM Capture Source" : "PCM Playback Sink");
    p->endpoint = mixer_get_ctl_by_name(p->mixer, endpoint_name(p));
    p->id = device_id(p->mixer, p->endpoint);
    if (!p->route || p->id < 0) goto fail;
    struct pcm *pcm = pcm_open(0, 0, p->input ? PCM_IN : PCM_OUT, &config);
    if (!pcm || !pcm_is_ready(pcm)) {
        if (pcm) pcm_close(pcm);
        goto fail;
    }
    long tuple[] = {0, p->id, 1};
    if (enable_endpoint(p->endpoint, p->id)) {
        pcm_close(pcm);
        goto fail;
    }
    p->pcm = pcm;
    if (mixer_ctl_set_array(p->route, tuple, 3) < 0) goto fail;
    return 0;
fail:
    ALOGE("Unable to route %s", endpoint_name(p));
    stop_locked(p);
    return -EIO;
}

static int standby_path(struct path *p) {
    pthread_mutex_lock(&p->lock);
    pthread_mutex_lock(&card_lock);
    stop_locked(p);
    pthread_mutex_unlock(&card_lock);
    pthread_mutex_unlock(&p->lock);
    return 0;
}

static int route_path(struct path *p, const char *kv) {
    struct str_parms *params = str_parms_create_str(kv);
    if (!params) return -ENOMEM;
    int device, rc = 0;
    if (str_parms_get_int(params, AUDIO_PARAMETER_STREAM_ROUTING, &device) >= 0 && device) {
        pthread_mutex_lock(&p->lock);
        pthread_mutex_lock(&card_lock);
        if (p->devices != (audio_devices_t)device) {
            stop_locked(p);
            p->devices = device;
        }
        if (!p->input && output_device != p->devices) {
            output_device = p->devices;
            if (voice_card) {
                end_voice();
                rc = select_voice();
            }
        }
        pthread_mutex_unlock(&card_lock);
        pthread_mutex_unlock(&p->lock);
    }
    str_parms_destroy(params);
    return rc;
}
