/* Host-only test for PCM routing and error handling. */
#define __unused __attribute__((unused))
#include "../audio/audio_hw.c"
#include <assert.h>

struct mixer { int live; };
struct mixer_ctl { const char *name; int enabled; };
struct pcm { int live; };
static struct mixer card;
static struct pcm playback, capture;
static struct mixer_ctl controls[] = {
    {"Count"}, {"Voice"}, {"Voice Call"}, {"VoiceMute"}, {"VoiceVolume"},
    {"PCM Capture Source"}, {"PCM Playback Sink"}, {"Sound Device Loopback"},
    {"handset_rx"}, {"handset_tx"}, {"speaker_stereo_rx"}, {"speaker_mono_tx"},
    {"headset_stereo_rx"}, {"headset_mono_tx"}, {"nomic_headset_stereo_rx"}
};
static int fail_route;
static long volume, mute;
struct mixer *mixer_open(unsigned card_id) {
    assert(card_id == 0);
    card.live++;
    return &card;
}
void mixer_close(struct mixer *m) { assert(--m->live >= 0); }
unsigned mixer_get_num_ctls(struct mixer *m) { return sizeof(controls)/sizeof(controls[0]); }
struct mixer_ctl *mixer_get_ctl(struct mixer *m, unsigned i) { return controls + i; }
struct mixer_ctl *mixer_get_ctl_by_name(struct mixer *m, const char *name) {
    for (unsigned i = 0; i < mixer_get_num_ctls(m); i++)
        if (!strcmp(controls[i].name, name)) return &controls[i];
    return NULL;
}
int mixer_ctl_get_value(struct mixer_ctl *c, unsigned id) { assert(c == controls); return 8; }
int mixer_ctl_set_value(struct mixer_ctl *c, unsigned id, int value) {
    assert(c && id == 0 && value != c->enabled);
    c->enabled = value;
    return 0;
}
int mixer_ctl_set_array(struct mixer_ctl *c, const void *v, size_t count) {
    const long *a = v;
    if (c == controls+3) { assert(count == 2 && a[0] == 2); mute = a[1]; }
    if (c == controls+4) { assert(count == 2 && a[0] == 1); volume = a[1]; }
    if (c == controls+5 || c == controls+6) {
        assert(count == 3 && a[0] == 0 && controls[8+a[1]].enabled);
        if (fail_route && a[2]) return -EIO;
    }
    return 0;
}
struct pcm *pcm_open(unsigned card_id, unsigned device, unsigned flags, struct pcm_config *cfg) {
    assert(!card_id && !device && cfg->rate == 48000 && cfg->period_count == 2);
    assert(cfg->channels * cfg->period_size * 2 == 4800);
    struct pcm *p = flags & PCM_IN ? &capture : &playback;
    assert(!p->live);
    p->live = 1;
    return p;
}
int pcm_is_ready(struct pcm *p) { return p->live; }
int pcm_close(struct pcm *p) { assert(p->live); p->live = 0; return 0; }
int pcm_read(struct pcm *p, void *b, unsigned n) { memset(b, 1, n); return 0; }
int pcm_write(struct pcm *p, const void *b, unsigned n) { return 0; }
int __android_log_print(int pri, const char *tag, const char *fmt, ...) { return 0; }
struct str_parms *str_parms_create_str(const char *s) { return (struct str_parms *)s; }
void str_parms_destroy(struct str_parms *p) {}
int str_parms_get_int(struct str_parms *p, const char *key, int *out) {
    return sscanf((const char *)p,"routing=%d",out) == 1 ? 0 : -1;
}

int main(void) {
    struct holiday_audio_device dev = {0};
    struct audio_stream_out *out;
    struct audio_stream_in *in;
    struct audio_config cfg = {.sample_rate = 44100};
    unsigned char buf[4800] = {0};
    assert(adev_open_output_stream(&dev.device,0,2,0,&cfg,&out,NULL) == -EINVAL);
    assert(!adev_open_output_stream(&dev.device,0,2,0,&cfg,&out,NULL));
    assert(!out->common.set_parameters(&out->common, "routing=2"));
    assert(out->write(out,buf,sizeof(buf)) == sizeof(buf));
    assert(controls[10].enabled);
    assert(!adev_set_mode(&dev.device, AUDIO_MODE_IN_CALL));
    assert(controls[11].enabled && controls[2].enabled);
    assert(!adev_set_voice_volume(&dev.device,0.6f) && volume == 2);
    assert(!adev_set_mic_mute(&dev.device,true) && mute);
    assert(!out->common.standby(&out->common) && controls[10].enabled);
    assert(!out->common.set_parameters(&out->common,"routing=4"));
    assert(!controls[10].enabled && controls[12].enabled && controls[13].enabled);
    assert(!adev_set_mode(&dev.device,AUDIO_MODE_NORMAL));
    assert(!controls[12].enabled && !controls[13].enabled);
    memset(&cfg,0,sizeof(cfg));
    assert(!adev_open_input_stream(&dev.device,0,AUDIO_DEVICE_IN_BUILTIN_MIC,&cfg,&in,0,NULL,0));
    assert(in->read(in,buf,sizeof(buf)) == sizeof(buf) && !buf[0]);
    assert(!adev_set_mic_mute(&dev.device,false));
    assert(in->read(in,buf,sizeof(buf)) == sizeof(buf) && buf[0] == 1);
    adev_close_input_stream(&dev.device,in);
    fail_route = 1;
    assert(out->write(out,buf,sizeof(buf)) == -EIO);
    adev_close_output_stream(&dev.device,out);
    assert(!card.live && !playback.live && !capture.live);
    for (unsigned i=0; i<mixer_get_num_ctls(&card); i++) assert(!controls[i].enabled);
    puts("PCM, voice, mute, route switch and rollback passed with mock ALSA");
}
