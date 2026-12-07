#ifndef AUDIO_HAL_H
#define AUDIO_HAL_H

#include <stdint.h>

// 初始化音频设备 (返回 0 成功，-1 失败)
int audio_hal_init(void);

// 释放音频设备
void audio_hal_deinit(void);

// 录音：录 duration_ms 毫秒，PCM 数据写到 buf，返回实际字节数，失败返回 -1
int audio_hal_record(void *buf, int buf_size, int duration_ms);

// 播放：把 PCM 数据（16k/16bit/mono）写到喇叭，阻塞到播完
int audio_hal_play(const void *buf, int bytes);

// 快捷测试：录到文件
int audio_hal_record_to_file(const char *path, int duration_ms);

#endif