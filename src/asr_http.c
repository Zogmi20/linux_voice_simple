#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <curl/curl.h>

// 拿到的 access_token 填在这里！
#define ACCESS_TOKEN "24.310a9ecb264294921df9bca5cf753835.2592000.1799229192.282335-124825604"

// 接收百度返回数据的回调函数
size_t write_callback(void *ptr, size_t size, size_t nmemb, void *userdata) {
    strcat((char *)userdata, (char *)ptr);
    return size * nmemb;
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        printf("Usage: %s <pcm_file>\n", argv[0]);
        return -1;
    }

    // 1. 读取本地 PCM 文件
    FILE *fp = fopen(argv[1], "rb");
    if (!fp) {
        perror("open pcm file fail");
        return -1;
    }
    fseek(fp, 0, SEEK_END);
    long file_size = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    char *audio_data = malloc(file_size);
    fread(audio_data, 1, file_size, fp);
    fclose(fp);

    // 2. 拼接百度 API 的 URL
    char url[1024];
    snprintf(url, sizeof(url), "https://vop.baidu.com/server_api?dev_pid=1537&cuid=123456&token=%s", ACCESS_TOKEN);

    // 3. 初始化 curl
    CURL *curl = curl_easy_init();
    if (!curl) return -1;

    struct curl_slist *headers = NULL;
    // 极其关键：百度要求必须是 audio/pcm;rate=16000
    headers = curl_slist_append(headers, "Content-Type: audio/pcm;rate=16000");

    char response[4096] = {0};

    curl_easy_setopt(curl, CURLOPT_URL, url);
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
    curl_easy_setopt(curl, CURLOPT_POSTFIELDS, audio_data);
    curl_easy_setopt(curl, CURLOPT_POSTFIELDSIZE, file_size);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_callback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, response);
    
    // 绕过 SSL 证书校验（因为板子证书可能不全）
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0L);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 0L);

    printf("正在发送音频到百度识别...\n");
    CURLcode res = curl_easy_perform(curl);

    if (res != CURLE_OK) {
        fprintf(stderr, "curl_easy_perform() failed: %s\n", curl_easy_strerror(res));
    } else {
        // 百度返回的是 JSON，大概是：{"err_no":0,"err_msg":"success.","result":["你好"]}
        printf("百度返回:\n%s\n", response);
    }

    curl_easy_cleanup(curl);
    curl_slist_free_all(headers);
    free(audio_data);
    return 0;
}