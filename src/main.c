#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "audio_hal.h"
#include "asr_http.h"
#include "llm_http.h"
#include "tts_http.h"

int main() {
    printf("=================================\n");
    printf("   智能语音终端启动 (V1.0)\n");
    printf("=================================\n");
    
    int max_pcm = 1024 * 1024 * 2; // 2MB缓冲，足够录十几秒
    char *record_data = malloc(max_pcm);
    char *tts_data = malloc(max_pcm);
    char asr_text[1024] = {0};
    char llm_reply[2048] = {0};

    if (audio_hal_init() < 0) {
        printf("音频初始化失败！\n");
        return -1;
    }

    int round = 0;
    while (1) {
        round++;
        printf("\n--- 第 %d 轮对话 ---\n", round);
        printf("[提示] 请说话 (录音 5 秒)...\n");
        
        // 1. 录 5 秒音 (你可以改为 8000 毫秒，看实际需求)
        int record_len = audio_hal_record(record_data, max_pcm, 5000);
        
        // 如果录音基本没声音（全是底噪），直接跳过
        if (record_len <= 0) continue;

        printf("[1/3] 正在识别语音...\n");
        // 2. 调百度 ASR
        if (baidu_asr_recog(record_data, record_len, asr_text, sizeof(asr_text)) == 0) {
            // 如果你没说话，百度可能会返回空字符串，这里过滤一下
            if (strlen(asr_text) < 2) {
                printf("    => 没有识别到有效内容，请再说一遍。\n");
                continue;
            }
            printf("    => 你说：%s\n", asr_text);
            
            printf("[2/3] 正在思考回答...\n");
            // 3. 调大模型 LLM
            if (call_llm_api(asr_text, llm_reply, sizeof(llm_reply)) == 0) {
                printf("    => 大模型：%s\n", llm_reply);
                
                printf("[3/3] 正在生成语音...\n");
                // 4. 调百度 TTS
                int tts_len = baidu_tts_speak(llm_reply, tts_data, max_pcm);
                if (tts_len > 0) {
                    printf("    => 正在播放回答...\n");
                    // 5. 播放
                    audio_hal_play(tts_data, tts_len);
                    printf("    => 本轮对话结束！\n");
                }
            }
        }
        
        printf("\n[系统提示] 进入待机状态 (输入 'q' 回车退出，直接回车开始下一轮)\n");
        char ch = getchar();
        if (ch == 'q' || ch == 'Q') {
            break;
        }
        // 清理缓冲区残留
        while(getchar() != '\n'); 
    }

    printf("系统已退出。\n");
    audio_hal_deinit();
    free(record_data);
    free(tts_data);
    return 0;
}