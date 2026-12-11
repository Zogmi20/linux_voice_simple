#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/un.h>

#include "audio_hal.h"
#include "asr_http.h"
#include "llm_http.h"
#include "tts_http.h"
#include "config.h"

#define SOCKET_PATH "/tmp/doro_socket"

int main() {
    int server_fd, client_fd;
    struct sockaddr_un server_addr;

    // 1. 创建 Socket
    server_fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (server_fd == -1) {
        perror("Socket creation failed");
        return -1;
    }

    unlink(SOCKET_PATH);

    // 2. 配置地址
    server_addr.sun_family = AF_UNIX;
    strncpy(server_addr.sun_path, SOCKET_PATH, sizeof(server_addr.sun_path) - 1);

    // 3. 绑定
    if (bind(server_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) == -1) {
        perror("Bind failed");
        close(server_fd);
        return -1;
    }

    // 4. 监听
    if (listen(server_fd, 5) == -1) {
        perror("Listen failed");
        close(server_fd);
        return -1;
    }

    printf("[C后端] 启动完毕，正在监听 %s ...\n", SOCKET_PATH);

    // 申请内存
    int max_pcm = 1024 * 1024 * 2;
    char *record_data = malloc(max_pcm);
    char *tts_data = malloc(max_pcm);
    char asr_text[1024] = {0};
    char llm_reply[2048] = {0};

    // 初始化硬件
    if (audio_hal_init() < 0) {
        printf("音频初始化失败！\n");
        return -1;
    }

    while (1) {
        // 等待客户端连接
        client_fd = accept(server_fd, NULL, NULL);
        if (client_fd == -1) continue;
        printf("[C后端] Qt 客户端已连接！\n");

        // ================= 内层循环 =================
        while (1) {
            char cmd[512] = {0}; 
            ssize_t bytes_read = read(client_fd, cmd, sizeof(cmd) - 1);
            
            if (bytes_read <= 0) {
                printf("[C后端] Qt 客户端断开连接。\n");
                break;
            }

            // ---------------- 1. 解析配置指令 ----------------
            if (strstr(cmd, "CONFIG:") != NULL) {
                printf("[C后端] 收到配置更新指令...\n");
                
                char *config_str = strstr(cmd, "CONFIG:") + 7;
                char *token = strtok(config_str, "|\r\n");
                if (token) { strncpy(g_baidu_key, token, 255); g_baidu_key[255] = '\0'; }
                
                token = strtok(NULL, "|\r\n");
                if (token) { strncpy(g_baidu_secret, token, 255); g_baidu_secret[255] = '\0'; }
                
                token = strtok(NULL, "|\r\n");
                if (token) { strncpy(g_zhipu_key, token, 255); g_zhipu_key[255] = '\0'; }
                
                printf("[C后端] 密钥配置已更新！当前百度Key: %s...\n", g_baidu_key);
                continue;
            }

            // ---------------- 2. 解析纯文本 LLM 测试 ----------------
            if (strstr(cmd, "LLM:") != NULL) {
                char text[512] = {0};
                if (sscanf(strstr(cmd, "LLM:") + 4, "%511[^\r\n]", text) == 1) {
                    printf("[C后端] 收到 LLM 测试指令: [%s]\n", text);
                    if (call_llm_api(text, llm_reply, sizeof(llm_reply)) == 0) {
                        char msg[2048];
                        snprintf(msg, sizeof(msg), "DORO:%s\n", llm_reply);
                        write(client_fd, msg, strlen(msg));
                    } else {
                        write(client_fd, "ERROR:LLM_FAILED\n", 17);
                    }
                }
                // 不要 continue，让后面的 TTS 有机会执行！
            }
            
            // ---------------- 3. 解析纯文本 TTS 测试 ----------------
            if (strstr(cmd, "TTS:") != NULL) {
                char text[512] = {0};
                if (sscanf(strstr(cmd, "TTS:") + 4, "%511[^\r\n]", text) == 1) {
                    printf("[C后端] 收到 TTS 测试指令: [%s]\n", text);
                    
                    printf("[C后端] 准备请求百度 TTS...\n"); // 探针 1
                    int tts_len = baidu_tts_speak(text, tts_data, max_pcm);
                    printf("[C后端] 百度 TTS 返回长度: %d\n", tts_len); // 探针 2
                    
                    if (tts_len > 0) {
                        printf("[C后端] 准备播放音频，长度: %d\n", tts_len); // 探针 3
                        audio_hal_play(tts_data, tts_len);
                        printf("[C后端] 音频播放完毕\n"); // 探针 4
                        write(client_fd, "STATE:IDLE\n", 11);
                    } else {
                        printf("[C后端] 百度 TTS 合成失败或返回空\n");
                        write(client_fd, "ERROR:TTS_FAILED\n", 17);
                    }
                }
               
            }
            // ---------------- 4. 解析录音指令 ----------------
            if (strstr(cmd, "START") != NULL) {
                printf("[C后端] 收到 START 指令，开始工作流...\n");

                if (strlen(g_baidu_key) < 5 || strlen(g_zhipu_key) < 5) {
                    printf("[C后端] 警告：尚未配置有效的 API Key，拦截本次请求。\n");
                    write(client_fd, "ERROR:NO_CONFIG\n", 16);
                    write(client_fd, "STATE:IDLE\n", 11);
                    continue;
                }
                
                write(client_fd, "STATE:RECORDING\n", 16);
                
                int record_len = audio_hal_record(record_data, max_pcm, 5000);
                
                write(client_fd, "STATE:THINKING\n", 15);
                
                if (baidu_asr_recog(record_data, record_len, asr_text, sizeof(asr_text)) == 0) {
                    if (strlen(asr_text) < 2) {
                        write(client_fd, "ERROR:ASR_EMPTY\n", 16);
                        write(client_fd, "STATE:IDLE\n", 11);
                        continue;
                    }

                    char msg[2048];
                    snprintf(msg, sizeof(msg), "USER:%s\n", asr_text);
                    write(client_fd, msg, strlen(msg));
                    
                    if (call_llm_api(asr_text, llm_reply, sizeof(llm_reply)) == 0) {
                        snprintf(msg, sizeof(msg), "DORO:%s\n", llm_reply);
                        write(client_fd, msg, strlen(msg));
                        
                        write(client_fd, "STATE:SPEAKING\n", 15);
                        
                        int tts_len = baidu_tts_speak(llm_reply, tts_data, max_pcm);
                        if (tts_len > 0) {
                            audio_hal_play(tts_data, tts_len);
                        } else {
                            write(client_fd, "ERROR:TTS_FAILED\n", 17);
                        }
                    } else {
                        write(client_fd, "ERROR:LLM_FAILED\n", 17);
                    }
                } else {
                    write(client_fd, "ERROR:ASR_FAILED\n", 17);
                }

                write(client_fd, "STATE:IDLE\n", 11);
            }
        }
        // ================= 内层循环结束 =================

        close(client_fd);
        printf("[C后端] 本轮对话结束，等待下一次连接...\n");
    }

    audio_hal_deinit();
    free(record_data);
    free(tts_data);
    close(server_fd);
    return 0;
}