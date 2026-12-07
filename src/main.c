#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <curl/curl.h>
#include <cJSON.h>
#include <alsa/asoundlib.h>

// ===================== 【这里替换成自己的密钥】 =====================
#define API_KEY     "MtGPZfPxVngV2RGepey57uVf"
#define SECRET_KEY  "58ZfkanDNk5m8rncjTmFLPpruIOnsFH4"
#define CUID        "imx6ull"
#define TOKEN_URL   "shturl.cc/Yng4bWyUOfP9p7YQlLXzgpZ18gKzuo"
#define ASR_URL     "https://vop.baidu.com/server_api"
#define TTS_URL     "https://tsn.baidu.com/text2audio"

// ========================================================================

char g_token[256] = {0};
static char g_http_resp[4096];
static int g_resp_len = 0;

// curl 回调：接收服务器返回数据
static size_t http_write_cb(void *data, size_t size, size_t nmemb, void *arg)
{
    int len = size * nmemb;
    if (g_resp_len + len < sizeof(g_http_resp)-1)
    {
        memcpy(g_http_resp + g_resp_len, data, len);
        g_resp_len += len;
        g_http_resp[g_resp_len] = 0;
    }
    return len;
}

// 获取access_token
int get_access_token(void)
{
    CURL *curl = curl_easy_init();
    if (!curl) return -1;
    char url[512];
    snprintf(url, sizeof(url), "%s?grant_type=client_credentials&client_id=%s&client_secret=%s",
            TOKEN_URL, API_KEY, SECRET_KEY);

    g_resp_len = 0;
    curl_easy_setopt(curl, CURLOPT_URL, url);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, http_write_cb);
    curl_easy_perform(curl);
    curl_easy_cleanup(curl);

    cJSON *json = cJSON_Parse(g_http_resp);
    if (!json) return -1;
    cJSON *tok = cJSON_GetObjectItem(json, "access_token");
    if (!tok) {
        cJSON_Delete(json);
        return -1;
    }
    strncpy(g_token, tok->valuestring, sizeof(g_token)-1);
    cJSON_Delete(json);
    printf("[token] 获取成功: %s\n", g_token);
    return 0;
}

// 本地问答规则
void get_answer(const char *input, char *out_ans, int out_len)
{
    if (strstr(input, "苹果是什么"))
    {
        snprintf(out_ans, out_len, "苹果是一种水果，也可以指苹果公司。");
    }
    else if(strstr(input, "你好"))
    {
        snprintf(out_ans, out_len, "你好，我在。");
    }
    else
    {
        snprintf(out_ans, out_len, "我暂时听不懂这个问题。");
    }
}

// ALSA录音：录制pcm，返回pcm长度
int record_pcm(snd_pcm_t *handle, char *buf, int buf_max_len)
{
    int ret;
    int frames = 1024;
    int total = 0;
    printf("[录音] 按回车开始录音，说完按回车停止录音\n");
    getchar();
    printf("[录音] 开始录音...\n");
    while(total < buf_max_len)
    {
        ret = snd_pcm_readi(handle, buf + total, frames);
        if (ret < 0)
        {
            snd_pcm_recover(handle, ret, 0);
            continue;
        }
        total += ret * 2;
        char ch = getchar();
        if(ch == '\n')
        {
            printf("[录音] 停止录音\n");
            break;
        }
    }
    return total;
}

// 百度短语音识别：上传pcm，返回识别文字
int baidu_asr_recognize(char *pcm_buf, int pcm_len, char *result, int res_len)
{
    CURL *curl = curl_easy_init();
    if (!curl) return -1;

    curl_mime *mime = curl_mime_init(curl);
    curl_mimepart *part;

    g_resp_len = 0;
    curl_easy_setopt(curl, CURLOPT_URL, ASR_URL);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, http_write_cb);

    // token
    part = curl_mime_addpart(mime);
    curl_mime_name(part, "token");
    curl_mime_data(part, g_token, CURL_ZERO_TERMINATED);

    // cuid
    part = curl_mime_addpart(mime);
    curl_mime_name(part, "cuid");
    curl_mime_data(part, CUID, CURL_ZERO_TERMINATED);

    // 音频参数
    part = curl_mime_addpart(mime);
    curl_mime_name(part, "format");
    curl_mime_data(part, "pcm", CURL_ZERO_TERMINATED);

    part = curl_mime_addpart(mime);
    curl_mime_name(part, "rate");
    curl_mime_data(part, "16000", CURL_ZERO_TERMINATED);

    part = curl_mime_addpart(mime);
    curl_mime_name(part, "speech");
    curl_mime_data(part, pcm_buf, pcm_len);
    curl_mime_filename(part, "audio.pcm");

    curl_easy_setopt(curl, CURLOPT_MIMEPOST, mime);
    curl_easy_perform(curl);

    curl_mime_free(mime);
    curl_easy_cleanup(curl);

    cJSON *json = cJSON_Parse(g_http_resp);
    if (!json) return -1;
    cJSON *arr = cJSON_GetObjectItem(json, "result");
    if (!arr || !cJSON_IsArray(arr))
    {
        cJSON_Delete(json);
        return -1;
    }
    cJSON *str = cJSON_GetArrayItem(arr, 0);
    strncpy(result, str->valuestring, res_len-1);
    cJSON_Delete(json);
    return 0;
}

// TTS：文字转语音，直接通过管道交给aplay播放
int baidu_tts_play(const char *text)
{
    CURL *curl = curl_easy_init();
    if (!curl) return -1;
    char *esc = curl_easy_escape(curl, text, strlen(text));
    char post_data[1024];
    snprintf(post_data, sizeof(post_data),
        "tex=%s&tok=%s&cuid=%s&lan=zh&ctp=1&aue=6&spd=5",
        esc, g_token, CUID);
    curl_free(esc);

    FILE *fp = popen("aplay -t raw -c 1 -f S16_LE -r 16000 -q", "w");
    if (!fp)
    {
        curl_easy_cleanup(curl);
        return -1;
    }
    g_resp_len = 0;
    curl_easy_setopt(curl, CURLOPT_URL, TTS_URL);
    curl_easy_setopt(curl, CURLOPT_POSTFIELDS, post_data);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, fp);
    curl_easy_perform(curl);

    pclose(fp);
    curl_easy_cleanup(curl);
    return 0;
}

int main(void)
{
    snd_pcm_t *pcm_handle;
    char pcm_buf[16000*2*5]; // 最多5秒音频
    char asr_result[256] = {0};
    char answer[256] = {0};

    // 1. 获取token
    if(get_access_token() < 0)
    {
        printf("[error] 获取token失败！检查密钥\n");
        return -1;
    }

    // 2. 打开ALSA录音设备
    if (snd_pcm_open(&pcm_handle, "default", SND_PCM_STREAM_CAPTURE, 0) < 0)
    {
        printf("[error] 打开录音设备失败\n");
        return -1;
    }
    snd_pcm_set_params(pcm_handle, SND_PCM_FORMAT_S16_LE, SND_PCM_ACCESS_RW_INTERLEAVED,
                      1, 16000, 1, 50000);

    // 3. 录音
    int pcm_len = record_pcm(pcm_handle, pcm_buf, sizeof(pcm_buf));
    if (pcm_len <= 0)
    {
        snd_pcm_close(pcm_handle);
        return -1;
    }

    // 4. ASR识别
    if(baidu_asr_recognize(pcm_buf, pcm_len, asr_result, sizeof(asr_result)) == 0)
    {
        printf("[识别结果] %s\n", asr_result);
        get_answer(asr_result, answer, sizeof(answer));
        printf("[回答] %s\n", answer);
        baidu_tts_play(answer);
    }
    else
    {
        printf("[error] 识别失败，返回：%s\n", g_http_resp);
    }

    snd_pcm_close(pcm_handle);
    return 0;
}

