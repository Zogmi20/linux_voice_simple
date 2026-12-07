#include "audio_hal.h"
#include <alsa/asoundlib.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SAMPLE_RATE   16000
#define CHANNELS      1
#define FORMAT        SND_PCM_FORMAT_S16_LE
#define BYTES_PER_SEC (SAMPLE_RATE * 2 * CHANNELS)
#define PERIOD_FRAMES 1024

static snd_pcm_t *g_cap  = NULL;
static snd_pcm_t *g_play = NULL;

// 配置 PCM 参数
static int setup_pcm(snd_pcm_t *pcm)
{
    snd_pcm_hw_params_t *p;
    snd_pcm_hw_params_alloca(&p);
    snd_pcm_hw_params_any(pcm, p);
    
    // 交错模式
    snd_pcm_hw_params_set_access(pcm, p, SND_PCM_ACCESS_RW_INTERLEAVED);
    // 16位小端
    snd_pcm_hw_params_set_format(pcm, p, FORMAT);
    // 单声道
    snd_pcm_hw_params_set_channels(pcm, p, CHANNELS);
    
    // 采样率 16000
    unsigned int rate = SAMPLE_RATE;
    snd_pcm_hw_params_set_rate_near(pcm, p, &rate, 0);
    
    // 周期大小
    snd_pcm_uframes_t frames = PERIOD_FRAMES;
    snd_pcm_hw_params_set_period_size_near(pcm, p, &frames, 0);
    
    int rc = snd_pcm_hw_params(pcm, p);
    if (rc < 0) { 
        fprintf(stderr, "hw_params: %s\n", snd_strerror(rc)); 
        return -1; 
    }
    snd_pcm_prepare(pcm);
    return 0;
}

int audio_hal_init(void)
{
    int rc;
    // 使用 plughw:0,0 自动适配硬件参数
    rc = snd_pcm_open(&g_cap, "plughw:0,0", SND_PCM_STREAM_CAPTURE, 0);
    if (rc < 0) { 
        fprintf(stderr, "open cap fail: %s\n", snd_strerror(rc)); 
        return -1; 
    }
    if (setup_pcm(g_cap) < 0) return -1;

    rc = snd_pcm_open(&g_play, "plughw:0,0", SND_PCM_STREAM_PLAYBACK, 0);
    if (rc < 0) { 
        fprintf(stderr, "open play fail: %s\n", snd_strerror(rc)); 
        return -1; 
    }
    if (setup_pcm(g_play) < 0) return -1;
    
    return 0;
}

void audio_hal_deinit(void)
{
    if (g_cap)  { snd_pcm_close(g_cap);  g_cap  = NULL; }
    if (g_play) { snd_pcm_close(g_play); g_play = NULL; }
}

int audio_hal_record(void *buf, int buf_size, int duration_ms)
{
    int need = BYTES_PER_SEC * duration_ms / 1000;
    if (need > buf_size) { 
        fprintf(stderr, "buf too small\n"); 
        return -1; 
    }

    char *p = (char *)buf;
    int got = 0;
    while (got < need) {
        int remain_frames = (need - got) / (2 * CHANNELS);
        int want = remain_frames < PERIOD_FRAMES ? remain_frames : PERIOD_FRAMES;
        
        int rc = snd_pcm_readi(g_cap, p + got, want);
        if (rc == -EPIPE) { 
            snd_pcm_prepare(g_cap); 
            continue; 
        }
        if (rc < 0) { 
            fprintf(stderr, "readi: %s\n", snd_strerror(rc)); 
            return -1; 
        }
        got += rc * 2 * CHANNELS;
    }
    return got;
}

int audio_hal_play(const void *buf, int bytes)
{
    const char *p = (const char *)buf;
    int sent = 0;
    while (sent < bytes) {
        int remain_frames = (bytes - sent) / (2 * CHANNELS);
        int want = remain_frames < PERIOD_FRAMES ? remain_frames : PERIOD_FRAMES;
        
        int rc = snd_pcm_writei(g_play, p + sent, want);
        if (rc == -EPIPE) { 
            snd_pcm_prepare(g_play); 
            continue; 
        }
        if (rc < 0) { 
            fprintf(stderr, "writei: %s\n", snd_strerror(rc)); 
            return -1; 
        }
        sent += rc * 2 * CHANNELS;
    }
    snd_pcm_drain(g_play);
    return sent;
}

int audio_hal_record_to_file(const char *path, int duration_ms)
{
    int size = BYTES_PER_SEC * duration_ms / 1000;
    void *buf = malloc(size);
    if (!buf) return -1;
    
    int n = audio_hal_record(buf, size, duration_ms);
    if (n > 0) {
        FILE *fp = fopen(path, "wb");
        if (fp) { 
            fwrite(buf, 1, n, fp); 
            fclose(fp); 
        }
    }
    free(buf);
    return n;
}