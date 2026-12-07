#include "audio_hal.h"
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    printf("=== Audio HAL Test ===\n");
    
    // 1. 初始化 ALSA（使用 16k 单声道）
    if (audio_hal_init() < 0) { 
        fprintf(stderr, "init fail!\n"); 
        return 1; 
    }
    
    // 2. 录 3 秒
    printf("Recording 3 seconds... Please speak!\n");
    int n = audio_hal_record_to_file("test.pcm", 3000);
    printf("Recorded %d bytes -> test.pcm\n", n);

    // 3. 回放
    printf("Playing back...\n");
    FILE *fp = fopen("test.pcm", "rb");
    if (fp) {
        static char buf[1024 * 1024]; // 1MB 缓冲
        int m = fread(buf, 1, sizeof(buf), fp);
        fclose(fp);
        // audio_hal_play(buf, m);
    }
    
    audio_hal_deinit();
    printf("=== Done! ===\n");
    return 0;
}