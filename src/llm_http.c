#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <curl/curl.h>
#include "cjson/cJSON.h"
#include "config.h"// 包含 API_KEY 和 SECRET_KEY


// 接收服务器返回数据的回调函数
static size_t write_callback(void *ptr, size_t size, size_t nmemb, void *userdata) {
    strcat((char *)userdata, (char *)ptr);
    return size * nmemb;
}

// 这是你以后要在主程序里调用的业务函数
int call_llm_api(const char *user_text, char *out_reply, int max_len) {
    char response[8192] = {0};
    CURL *curl = curl_easy_init();
    struct curl_slist *headers = NULL;
    
    // 构造鉴权头
    char auth_header[256];
    snprintf(auth_header, sizeof(auth_header), "Authorization: Bearer %s", ZHIPU_API_KEY);
    headers = curl_slist_append(headers, auth_header);
    headers = curl_slist_append(headers, "Content-Type: application/json");

    // 构造请求体
            char json_body[2048];
        snprintf(json_body, sizeof(json_body), 
        "{\"model\":\"glm-4-flash\",\"messages\":["
        "{\"role\":\"system\",\"content\":\"你是一个智能语音助手。请用一句通顺、完整、口语化的话来回答。严格控制在50个字以内。如果用户询问的词语在多个领域有多种含义，请用一句话将它们概括出来，像真人聊天一样直接给结论。\"},"
        "{\"role\":\"user\",\"content\":\"%s\"}"
        "]}", 
        user_text);

    curl_easy_setopt(curl, CURLOPT_URL, "https://open.bigmodel.cn/api/paas/v4/chat/completions");
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
    curl_easy_setopt(curl, CURLOPT_POSTFIELDS, json_body);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_callback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, response);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0L);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 0L);

    CURLcode res = curl_easy_perform(curl);
    int ret = -1;
    
    if(res == CURLE_OK) {
        cJSON *root = cJSON_Parse(response);
        if (root) {
            cJSON *choices = cJSON_GetObjectItem(root, "choices");
            if (choices && cJSON_IsArray(choices)) {
                cJSON *first_choice = cJSON_GetArrayItem(choices, 0);
                cJSON *message = cJSON_GetObjectItem(first_choice, "message");
                cJSON *content = cJSON_GetObjectItem(message, "content");
                if (content && cJSON_IsString(content)) {
                    // 把大模型的回答拷贝到你传进来的缓冲区里
                    strncpy(out_reply, content->valuestring, max_len - 1);
                    out_reply[max_len - 1] = '\0';
                    ret = 0; // 成功
                } else {
                    printf("\n[解析错误] 找不到 content 字段，原始返回: %s\n", response);
                }
            } else {
                printf("\n[解析错误] 找不到 choices 数组，原始返回: %s\n", response);
            }
            cJSON_Delete(root);
        } else {
            printf("\n[JSON格式错误] 返回的不是标准JSON，原始返回: %s\n", response);
        }
    } else {
        printf("\n[网络错误] curl执行失败: %s\n", curl_easy_strerror(res));
    }

    curl_easy_cleanup(curl);
    curl_slist_free_all(headers);
    return ret;
}

// ==========================================
// 下面这个 main 函数，仅仅是为了“独立测试”！
// 整合项目时，删掉即可。
// ==========================================
// int main() {
//     char reply[2048] = {0};
//     printf("正在向大模型提问...\n");
    
//     if (call_llm_api("苹果是什么？", reply, sizeof(reply)) == 0) {
//         printf("\n====== 大模型回答 ======\n%s\n========================\n", reply);
//     } else {
//         printf("调用失败！\n");
//     }
    
//     return 0;
// }