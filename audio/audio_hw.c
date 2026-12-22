/*
 * Copyright (C) 2011 The Android Open Source Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#define LOG_TAG "audio_hw_holiday"
//#define LOG_NDEBUG 0

#include <errno.h>
#include <malloc.h>
#include <pthread.h>
#include <stdint.h>
#include <sys/time.h>

#include <cutils/log.h>

#include <hardware/hardware.h>
#include <system/audio.h>
#include <hardware/audio.h>

#include <string.h>
#include "pcm_route.h"

struct holiday_audio_device {
    struct audio_hw_device device;

};

struct holiday_stream_out {
    struct audio_stream_out stream;
    struct path path;
};

struct holiday_stream_in {
    struct audio_stream_in stream;
    struct path path;

};

static uint32_t out_get_sample_rate(const struct audio_stream *stream)
{
    return RATE;
}

static int out_set_sample_rate(struct audio_stream *stream, uint32_t rate)
{
    ALOGV("out_set_sample_rate: %d", 0);
    return -ENOSYS;
}

static size_t out_get_buffer_size(const struct audio_stream *stream)
{
    return PERIOD_BYTES;
}

static audio_channel_mask_t out_get_channels(const struct audio_stream *stream)
{
    ALOGV("out_get_channels");
    return AUDIO_CHANNEL_OUT_STEREO;
}

static audio_format_t out_get_format(const struct audio_stream *stream)
{
    ALOGV("out_get_format");
    return AUDIO_FORMAT_PCM_16_BIT;
}

static int out_set_format(struct audio_stream *stream, audio_format_t format)
{
    ALOGV("out_set_format: %d",format);
    return -ENOSYS;
}

static int out_standby(struct audio_stream *stream)
{
    return standby_path(&((struct holiday_stream_out *)stream)->path);
}

static int out_dump(const struct audio_stream *stream, int fd)
{
    ALOGV("out_dump");
    return 0;
}

static int out_set_parameters(struct audio_stream *stream, const char *kvpairs)
{
    return route_path(&((struct holiday_stream_out *)stream)->path, kvpairs);
}

static char * out_get_parameters(const struct audio_stream *stream, const char *keys)
{
    ALOGV("out_get_parameters");
    return strdup("");
}

static uint32_t out_get_latency(const struct audio_stream_out *stream)
{
    return 2 * PERIOD_BYTES * 1000 / (RATE * 4);
}

static int out_set_volume(struct audio_stream_out *stream, float left,
                          float right)
{
    return -ENOSYS;
}

static ssize_t out_write(struct audio_stream_out *stream, const void* buffer,
                         size_t bytes)
{
    struct path *p = &((struct holiday_stream_out *)stream)->path;
    pthread_mutex_lock(&p->lock);
    pthread_mutex_lock(&card_lock);
    int rc = start_locked(p);
    pthread_mutex_unlock(&card_lock);
    if (!rc) rc = pcm_write(p->pcm, buffer, bytes);
    if (rc) {
        pthread_mutex_lock(&card_lock);
        stop_locked(p);
        pthread_mutex_unlock(&card_lock);
    }
    pthread_mutex_unlock(&p->lock);
    if (rc) usleep(bytes * 1000000ULL / (RATE * 4));
    return rc ? -EIO : (ssize_t)bytes;
}

static int out_get_render_position(const struct audio_stream_out *stream,
                                   uint32_t *dsp_frames)
{
    *dsp_frames = 0;
    ALOGV("out_get_render_position: dsp_frames: %p", dsp_frames);
    return -EINVAL;
}

static int out_add_audio_effect(const struct audio_stream *stream, effect_handle_t effect)
{
    ALOGV("out_add_audio_effect: %p", effect);
    return 0;
}

static int out_remove_audio_effect(const struct audio_stream *stream, effect_handle_t effect)
{
    ALOGV("out_remove_audio_effect: %p", effect);
    return 0;
}

static int out_get_next_write_timestamp(const struct audio_stream_out *stream,
                                        int64_t *timestamp)
{
    *timestamp = 0;
    ALOGV("out_get_next_write_timestamp: %ld", (long int)(*timestamp));
    return -EINVAL;
}

/** audio_stream_in implementation **/
static uint32_t in_get_sample_rate(const struct audio_stream *stream)
{
    return RATE;
}

static int in_set_sample_rate(struct audio_stream *stream, uint32_t rate)
{
    ALOGV("in_set_sample_rate: %d", rate);
    return -ENOSYS;
}

static size_t in_get_buffer_size(const struct audio_stream *stream)
{
    return PERIOD_BYTES;
}

static audio_channel_mask_t in_get_channels(const struct audio_stream *stream)
{
    ALOGV("in_get_channels: %d", AUDIO_CHANNEL_IN_MONO);
    return AUDIO_CHANNEL_IN_MONO;
}

static audio_format_t in_get_format(const struct audio_stream *stream)
{
    return AUDIO_FORMAT_PCM_16_BIT;
}

static int in_set_format(struct audio_stream *stream, audio_format_t format)
{
    return -ENOSYS;
}

static int in_standby(struct audio_stream *stream)
{
    return standby_path(&((struct holiday_stream_in *)stream)->path);
}

static int in_dump(const struct audio_stream *stream, int fd)
{
    return 0;
}

static int in_set_parameters(struct audio_stream *stream, const char *kvpairs)
{
    return route_path(&((struct holiday_stream_in *)stream)->path, kvpairs);
}

static char * in_get_parameters(const struct audio_stream *stream,
                                const char *keys)
{
    return strdup("");
}

static int in_set_gain(struct audio_stream_in *stream, float gain)
{
    return 0;
}

static ssize_t in_read(struct audio_stream_in *stream, void* buffer,
                       size_t bytes)
{
    struct holiday_stream_in *in = (struct holiday_stream_in *)stream;
    struct path *p = &in->path;
    pthread_mutex_lock(&p->lock);
    pthread_mutex_lock(&card_lock);
    int rc = start_locked(p);
    pthread_mutex_unlock(&card_lock);
    if (!rc) rc = pcm_read(p->pcm, buffer, bytes);
    if (rc) {
        pthread_mutex_lock(&card_lock);
        stop_locked(p);
        pthread_mutex_unlock(&card_lock);
    }
    pthread_mutex_lock(&card_lock);
    if (rc || mic_muted) memset(buffer, 0, bytes);
    pthread_mutex_unlock(&card_lock);
    pthread_mutex_unlock(&p->lock);
    if (rc) usleep(bytes * 1000000ULL / (RATE * 2));
    return rc ? -EIO : (ssize_t)bytes;
}

static uint32_t in_get_input_frames_lost(struct audio_stream_in *stream)
{
    return 0;
}

static int in_add_audio_effect(const struct audio_stream *stream, effect_handle_t effect)
{
    return 0;
}

static int in_remove_audio_effect(const struct audio_stream *stream, effect_handle_t effect)
{
    return 0;
}

static int adev_open_output_stream(struct audio_hw_device *dev,
                                   audio_io_handle_t handle,
                                   audio_devices_t devices,
                                   audio_output_flags_t flags,
                                   struct audio_config *config,
                                   struct audio_stream_out **stream_out,
                                   const char *address __unused)
{
    ALOGV("adev_open_output_stream...");

    struct holiday_stream_out *out;

    *stream_out = NULL;
    bool retry = (config->sample_rate && config->sample_rate != RATE) ||
        (config->channel_mask && config->channel_mask != AUDIO_CHANNEL_OUT_STEREO) ||
        (config->format && config->format != AUDIO_FORMAT_PCM_16_BIT);
    config->sample_rate = RATE;
    config->channel_mask = AUDIO_CHANNEL_OUT_STEREO;
    config->format = AUDIO_FORMAT_PCM_16_BIT;
    if (retry) return -EINVAL;
    out = (struct holiday_stream_out *)calloc(1, sizeof(struct holiday_stream_out));
    if (!out)
        return -ENOMEM;

    pthread_mutex_init(&out->path.lock, NULL);
    out->path.devices = devices;
    out->stream.common.get_sample_rate = out_get_sample_rate;
    out->stream.common.set_sample_rate = out_set_sample_rate;
    out->stream.common.get_buffer_size = out_get_buffer_size;
    out->stream.common.get_channels = out_get_channels;
    out->stream.common.get_format = out_get_format;
    out->stream.common.set_format = out_set_format;
    out->stream.common.standby = out_standby;
    out->stream.common.dump = out_dump;
    out->stream.common.set_parameters = out_set_parameters;
    out->stream.common.get_parameters = out_get_parameters;
    out->stream.common.add_audio_effect = out_add_audio_effect;
    out->stream.common.remove_audio_effect = out_remove_audio_effect;
    out->stream.get_latency = out_get_latency;
    out->stream.set_volume = out_set_volume;
    out->stream.write = out_write;
    out->stream.get_render_position = out_get_render_position;
    out->stream.get_next_write_timestamp = out_get_next_write_timestamp;

    *stream_out = &out->stream;
    return 0;
}

static void adev_close_output_stream(struct audio_hw_device *dev,
                                     struct audio_stream_out *stream)
{
    struct path *p = &((struct holiday_stream_out *)stream)->path;
    standby_path(p);
    pthread_mutex_destroy(&p->lock);
    free(stream);
}

static int adev_set_parameters(struct audio_hw_device *dev, const char *kvpairs)
{
    ALOGV("adev_set_parameters");
    return -ENOSYS;
}

static char * adev_get_parameters(const struct audio_hw_device *dev,
                                  const char *keys)
{
    ALOGV("adev_get_parameters");
    return strdup("");
}

static int adev_init_check(const struct audio_hw_device *dev)
{
    ALOGV("adev_init_check");
    return 0;
}

static int adev_set_voice_volume(struct audio_hw_device *dev, float volume)
{
    pthread_mutex_lock(&card_lock);
    int rc = -EINVAL;
    if (volume >= 0 && volume <= 1) {
        voice_level = 5 - (int)((volume * 100 + 0.5f) / 20);
        rc = set_voice("VoiceVolume", 1, voice_level);
    }
    pthread_mutex_unlock(&card_lock);
    return rc;
}

static int adev_set_master_volume(struct audio_hw_device *dev, float volume)
{
    ALOGV("adev_set_master_volume: %f", volume);
    return -ENOSYS;
}

static int adev_get_master_volume(struct audio_hw_device *dev, float *volume)
{
    ALOGV("adev_get_master_volume: %f", *volume);
    return -ENOSYS;
}

static int adev_set_master_mute(struct audio_hw_device *dev, bool muted)
{
    ALOGV("adev_set_master_mute: %d", muted);
    return -ENOSYS;
}

static int adev_get_master_mute(struct audio_hw_device *dev, bool *muted)
{
    ALOGV("adev_get_master_mute: %d", *muted);
    return -ENOSYS;
}

static int adev_set_mode(struct audio_hw_device *dev, audio_mode_t mode)
{
    pthread_mutex_lock(&card_lock);
    int rc = 0;
    if (mode == AUDIO_MODE_IN_CALL) {
        if (!voice_card) rc = select_voice();
    } else {
        end_voice();
    }
    pthread_mutex_unlock(&card_lock);
    return rc;
}

static int adev_set_mic_mute(struct audio_hw_device *dev, bool state)
{
    pthread_mutex_lock(&card_lock);
    mic_muted = state;
    int rc = set_voice("VoiceMute", 2, state);
    pthread_mutex_unlock(&card_lock);
    return rc;
}

static int adev_get_mic_mute(const struct audio_hw_device *dev, bool *state)
{
    pthread_mutex_lock(&card_lock);
    *state = mic_muted;
    int rc = 0;
    pthread_mutex_unlock(&card_lock);
    return rc;
}

static size_t adev_get_input_buffer_size(const struct audio_hw_device *dev,
                                         const struct audio_config *config)
{
    return PERIOD_BYTES;
}

static int adev_open_input_stream(struct audio_hw_device *dev,
                                  audio_io_handle_t handle,
                                  audio_devices_t devices,
                                  struct audio_config *config,
                                  struct audio_stream_in **stream_in,
                                  audio_input_flags_t flags __unused,
                                  const char *address __unused,
                                  audio_source_t source __unused)
{
    ALOGV("adev_open_input_stream...");

    struct holiday_stream_in *in;

    *stream_in = NULL;
    bool retry = (config->sample_rate && config->sample_rate != RATE) ||
        (config->channel_mask && config->channel_mask != AUDIO_CHANNEL_IN_MONO) ||
        (config->format && config->format != AUDIO_FORMAT_PCM_16_BIT);
    config->sample_rate = RATE;
    config->channel_mask = AUDIO_CHANNEL_IN_MONO;
    config->format = AUDIO_FORMAT_PCM_16_BIT;
    if (retry) return -EINVAL;
    in = (struct holiday_stream_in *)calloc(1, sizeof(struct holiday_stream_in));
    if (!in)
        return -ENOMEM;

    pthread_mutex_init(&in->path.lock, NULL);
    in->path.devices = devices;
    in->path.input = true;

    in->stream.common.get_sample_rate = in_get_sample_rate;
    in->stream.common.set_sample_rate = in_set_sample_rate;
    in->stream.common.get_buffer_size = in_get_buffer_size;
    in->stream.common.get_channels = in_get_channels;
    in->stream.common.get_format = in_get_format;
    in->stream.common.set_format = in_set_format;
    in->stream.common.standby = in_standby;
    in->stream.common.dump = in_dump;
    in->stream.common.set_parameters = in_set_parameters;
    in->stream.common.get_parameters = in_get_parameters;
    in->stream.common.add_audio_effect = in_add_audio_effect;
    in->stream.common.remove_audio_effect = in_remove_audio_effect;
    in->stream.set_gain = in_set_gain;
    in->stream.read = in_read;
    in->stream.get_input_frames_lost = in_get_input_frames_lost;

    *stream_in = &in->stream;
    return 0;
}

static void adev_close_input_stream(struct audio_hw_device *dev,
                                   struct audio_stream_in *in)
{
    struct path *p = &((struct holiday_stream_in *)in)->path;
    standby_path(p);
    pthread_mutex_destroy(&p->lock);
    free(in);
}

static int adev_dump(const audio_hw_device_t *device, int fd)
{
    ALOGV("adev_dump");
    return 0;
}

static int adev_close(hw_device_t *device)
{
    ALOGV("adev_close");
    pthread_mutex_lock(&card_lock);
    end_voice();
    pthread_mutex_unlock(&card_lock);
    free(device);
    return 0;
}

static int adev_open(const hw_module_t* module, const char* name,
                     hw_device_t** device)
{
    ALOGV("adev_open: %s", name);

    struct holiday_audio_device *adev;

    if (strcmp(name, AUDIO_HARDWARE_INTERFACE) != 0)
        return -EINVAL;

    adev = calloc(1, sizeof(struct holiday_audio_device));
    if (!adev)
        return -ENOMEM;

    adev->device.common.tag = HARDWARE_DEVICE_TAG;
    adev->device.common.version = AUDIO_DEVICE_API_VERSION_2_0;
    adev->device.common.module = (struct hw_module_t *) module;
    adev->device.common.close = adev_close;

    adev->device.init_check = adev_init_check;
    adev->device.set_voice_volume = adev_set_voice_volume;
    adev->device.set_master_volume = adev_set_master_volume;
    adev->device.get_master_volume = adev_get_master_volume;
    adev->device.set_master_mute = adev_set_master_mute;
    adev->device.get_master_mute = adev_get_master_mute;
    adev->device.set_mode = adev_set_mode;
    adev->device.set_mic_mute = adev_set_mic_mute;
    adev->device.get_mic_mute = adev_get_mic_mute;
    adev->device.set_parameters = adev_set_parameters;
    adev->device.get_parameters = adev_get_parameters;
    adev->device.get_input_buffer_size = adev_get_input_buffer_size;
    adev->device.open_output_stream = adev_open_output_stream;
    adev->device.close_output_stream = adev_close_output_stream;
    adev->device.open_input_stream = adev_open_input_stream;
    adev->device.close_input_stream = adev_close_input_stream;
    adev->device.dump = adev_dump;

    pthread_once(&initialized, load_calibration);
    *device = &adev->device.common;

    return 0;
}

static struct hw_module_methods_t hal_module_methods = {
    .open = adev_open,
};

struct audio_module HAL_MODULE_INFO_SYM = {
    .common = {
        .tag = HARDWARE_MODULE_TAG,
        .module_api_version = AUDIO_MODULE_API_VERSION_0_1,
        .hal_api_version = HARDWARE_HAL_API_VERSION,
        .id = AUDIO_HARDWARE_MODULE_ID,
        .name = "HTC Holiday PCM",
        .author = "The Android Open Source Project",
        .methods = &hal_module_methods,
    },
};
