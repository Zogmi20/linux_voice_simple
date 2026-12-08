#include "tts_http.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <curl/curl.h>
#include "config.h"   // 包含 API_KEY 和 SECRET_KEY


// 接收 Token 的回调
static size_t token_write_cb(void *ptr, size_t size, size_t nmemb, void *userdata) {
    strncat((char *)userdata, (char *)ptr, size * nmemb);
    return size * nmemb;
}

// 接收 PCM 音频的回调
static size_t pcm_write_cb(void *ptr, size_t size, size_t nmemb, void *userdata) {
    char **pcm_ptr = (char **)userdata;
    int *pcm_len = (int *)(pcm_ptr + 1); // 用指针传递长度，稍微有点 trick

    // 简单起见，这里直接用全局/外部变量接收，但为了接口干净，我们用结构体或传入指针数组
    // 实际上为了工程整洁，我们通过传入的二级指针追加
    return size * nmemb;
}

// 换个更清晰的写法：用一个结构体存放返回的 PCM
typedef struct {
    char *buf;
    int max_len;
    int current_len;
} PCMBuffer;

static size_t pcm_cb(void *ptr, size_t size, size_t nmemb, void *userdata) {
    PCMBuffer *pcm = (PCMBuffer *)userdata;
    size_t real_size = size * nmemb;
    
    if (pcm->current_len + real_size > pcm->max_len) {
        real_size = pcm->max_len - pcm->current_len;
    }
    
    if (real_size > 0) {
        memcpy(pcm->buf + pcm->current_len, ptr, real_size);
        pcm->current_len += real_size;
    }
    return size * nmemb; // 必须返回原大小，否则 curl 会报错
}

// 简易 URL 编码函数（处理中文）
static void url_encode(const char *str, char *out) {
    static const char *hex = "0123456789ABCDEF";
    while (*str) {
        unsigned char c = (unsigned char)*str++;
        if (isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') {
            *out++ = c;
        } else {
            *out++ = '%';
            *out++ = hex[c >> 4];
            *out++ = hex[c & 15];
        }
    }
    *out = '\0';
}

int baidu_tts_speak(const char *text, char *pcm_buf, int max_buf_size) {
    CURL *curl;
    CURLcode res;
    char token_json[2048] = {0};
    char token_url[512];

    // 1. 获取 Token
    curl = curl_easy_init();
    snprintf(token_url, sizeof(token_url), 
             "https://aip.baidubce.com/oauth/2.0/token?grant_type=client_credentials&client_id=%s&client_secret=%s",
             API_KEY, SECRET_KEY);
             
    curl_easy_setopt(curl, CURLOPT_URL, token_url);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, token_write_cb);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, token_json);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0L);
    curl_easy_perform(curl);
    curl_easy_cleanup(curl);

    // 提取 access_token
    char *token = strstr(token_json, "access_token\":\"");
    if (!token) {
        fprintf(stderr, "TTS 获取 Token 失败: %s\n", token_json);
        return -1;
    }
    token += 15;
    *(strchr(token, '"')) = '\0';

    // 2. 对要朗读的文字进行 URL 编码
    char encoded_text[1024] = {0};
    url_encode(text, encoded_text);

    // 3. 请求 TTS（aue=6 代表返回 PCM 格式）
    curl = curl_easy_init();
    char tts_url[2048];
    snprintf(tts_url, sizeof(tts_url), 
             "https://tsn.baidu.com/text2audio?tex=%s&lan=zh&cuid=123456&ctp=1&tok=%s&aue=6", 
             encoded_text, token);
    
    // 使用结构体接收数据
    PCMBuffer pcm = {pcm_buf, max_buf_size, 0};
    
    curl_easy_setopt(curl, CURLOPT_URL, tts_url);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, pcm_cb);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &pcm);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0L);
    
    printf("正在合成语音...\n");
    res = curl_easy_perform(curl);
    curl_easy_cleanup(curl);
    
    if (res != CURLE_OK) {
        fprintf(stderr, "TTS 网络请求失败: %s\n", curl_easy_strerror(res));
        return -1;
    }

    return pcm.current_len; // 返回实际生成的字节数
}

// #include <alsa/asoundlib.h>
// #include <unistd.h>
// int main() {
//     int max_pcm_size = 1024 * 1024;
//     char *pcm_data = malloc(max_pcm_size);
//     const char *reply_text = "这是直接测试。";

//     int pcm_len = baidu_tts_speak(reply_text, pcm_data, max_pcm_size);
//     if (pcm_len > 0) {
//         printf("合成成功，字节数：%d，开始原生播放...\n", pcm_len);
        
//         snd_pcm_t *pcm;
//         // 使用 default
//         int rc = snd_pcm_open(&pcm, "default", SND_PCM_STREAM_PLAYBACK, 0);
//         if (rc < 0) {
//             printf("打开设备失败\n");
//             return -1;
//         }
        
//         // 使用最傻瓜的 set_params 设置: 16k, 单声道, 16位
//         snd_pcm_set_params(pcm, SND_PCM_FORMAT_S16_LE, 
//                            SND_PCM_ACCESS_RW_INTERLEAVED, 
//                            1, 16000, 1, 500000);

//         printf("正在向内核塞数据...\n");
//         // 写入数据（注意写入的是帧数，即 字节数 / 2）
//         rc = snd_pcm_writei(pcm, pcm_data, pcm_len / 2);
//         if (rc < 0) {
//             printf("写入失败: %s\n", snd_strerror(rc));
//         } else {
//             printf("成功写入 %d 帧，开始等待播放...\n", rc);
//         }

//         // 强制等待放完
//         snd_pcm_drain(pcm);
//         printf("播放结束！\n");
        
//         snd_pcm_close(pcm);
//     }
//     free(pcm_data);
//     return 0;
// }