#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <curl/curl.h>
#include "cjson/cJSON.h"
#include "asr_http.h"
#include "config.h"      // 包含全局密钥声明

// 接收 HTTP 响应的回调
static size_t write_cb(void *ptr, size_t size, size_t nmemb, void *userdata) {
    strncat((char *)userdata, (char *)ptr, size * nmemb);
    return size * nmemb;
}

// 核心函数：传入内存里的 PCM 数据，返回识别出的文字
int baidu_asr_recog(const char *pcm_data, int pcm_len, char *out_text, int max_len) {
    CURL *curl = curl_easy_init();
    char token_json[2048] = {0};
    char token_url[1024]; // 加大缓冲区，防止长 Key 截断
    int ret = -1;

    // 1. 自动获取 Token (使用全局变量)
    snprintf(token_url, sizeof(token_url), 
             "https://aip.baidubce.com/oauth/2.0/token?grant_type=client_credentials&client_id=%s&client_secret=%s",
             g_baidu_key, g_baidu_secret); // <--- 修改这里
             
    curl_easy_setopt(curl, CURLOPT_URL, token_url);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_cb);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, token_json);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0L);
    curl_easy_perform(curl);

    // 提取 access_token
    char *token = strstr(token_json, "access_token\":\"");
    if (!token) {
        fprintf(stderr, "ASR 获取 Token 失败\n");
        curl_easy_cleanup(curl);
        return -1;
    }
    token += 15;
    *(strchr(token, '"')) = '\0';

    // 2. 拼接语音识别 URL
    char asr_url[1024];
    snprintf(asr_url, sizeof(asr_url), 
             "https://vop.baidu.com/server_api?dev_pid=1537&cuid=123456&token=%s", token);
    
    char response[4096] = {0};
    struct curl_slist *headers = NULL;
    headers = curl_slist_append(headers, "Content-Type: audio/pcm;rate=16000");

    // 3. 发送内存里的音频数据
    curl_easy_setopt(curl, CURLOPT_URL, asr_url);
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
    curl_easy_setopt(curl, CURLOPT_POSTFIELDS, pcm_data);
    curl_easy_setopt(curl, CURLOPT_POSTFIELDSIZE, pcm_len);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_cb);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, response);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0L);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 0L);

    CURLcode res = curl_easy_perform(curl);

    // 4. 解析百度返回的 JSON
    if (res == CURLE_OK) {
        cJSON *root = cJSON_Parse(response);
        if (root) {
            cJSON *err_no = cJSON_GetObjectItem(root, "err_no");
            if (err_no && err_no->valueint == 0) {
                cJSON *result = cJSON_GetObjectItem(root, "result");
                if (result && cJSON_IsArray(result) && cJSON_GetArraySize(result) > 0) {
                    cJSON *first = cJSON_GetArrayItem(result, 0);
                    if (first && cJSON_IsString(first)) {
                        strncpy(out_text, first->valuestring, max_len - 1);
                        out_text[max_len - 1] = '\0'; // 加上这行，确保字符串安全结尾
                        ret = 0; // 成功
                    }
                }
            } else {
                printf("ASR 识别失败，百度返回: %s\n", response);
            }
            cJSON_Delete(root);
        } else {
            printf("ASR JSON 解析失败，原始返回: %s\n", response);
        }
    } else {
        fprintf(stderr, "ASR 网络请求失败: %s\n", curl_easy_strerror(res));
    }

    curl_easy_cleanup(curl);
    curl_slist_free_all(headers);
    return ret;
}