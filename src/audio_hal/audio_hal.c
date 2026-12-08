#include "audio_hal.h"
#include <alsa/asoundlib.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define SAMPLE_RATE   16000
#define CHANNELS      1
#define FORMAT        SND_PCM_FORMAT_S16_LE
#define BYTES_PER_SEC (SAMPLE_RATE * 2 * CHANNELS)

static snd_pcm_t *g_cap  = NULL;
static snd_pcm_t *g_play = NULL;

int audio_hal_init(void)
{
    int rc;
    // 使用 default 设备，它最聪明，会自动适配
    rc = snd_pcm_open(&g_cap, "default", SND_PCM_STREAM_CAPTURE, 0);
    if (rc < 0) { 
        fprintf(stderr, "open cap fail: %s\n", snd_strerror(rc)); 
        return -1; 
    }
    // 傻瓜式设置录音参数
    snd_pcm_set_params(g_cap, FORMAT, SND_PCM_ACCESS_RW_INTERLEAVED, 
                       CHANNELS, SAMPLE_RATE, 1, 500000); // 1代表允许重采样

    rc = snd_pcm_open(&g_play, "default", SND_PCM_STREAM_PLAYBACK, 0);
    if (rc < 0) { 
        fprintf(stderr, "open play fail: %s\n", snd_strerror(rc)); 
        return -1; 
    }
    // 傻瓜式设置放音参数
    snd_pcm_set_params(g_play, FORMAT, SND_PCM_ACCESS_RW_INTERLEAVED, 
                       CHANNELS, SAMPLE_RATE, 1, 500000); // 1代表允许重采样
    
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
    if (need > buf_size) return -1;

    char *p = (char *)buf;
    int got = 0;
    while (got < need) {
        int remain_frames = (need - got) / (2 * CHANNELS);
        int want = remain_frames < 1024 ? remain_frames : 1024;
        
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
    int sent_frames = 0;
    int total_frames = bytes / 2; // 总帧数

    // 强制重置播放状态
    snd_pcm_prepare(g_play);

    while (sent_frames < total_frames) {
        int remain = total_frames - sent_frames;
        int want = remain < 1024 ? remain : 1024;
        
        int rc = snd_pcm_writei(g_play, p + (sent_frames * 2), want);
        if (rc < 0) { 
            // 尝试恢复硬件状态
            snd_pcm_recover(g_play, rc, 1);
            continue; 
        }
        sent_frames += rc;
    }
    
    // 等待硬件播放完毕
    snd_pcm_drain(g_play);
    // 重置状态，防止下次没声音
    snd_pcm_drop(g_play);
    
    return bytes;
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