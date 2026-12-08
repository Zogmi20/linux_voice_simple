#ifndef LLM_HTTP_H
#define LLM_HTTP_H

// 大模型对话：传入用户文字，回复文字写入 out_reply
// 成功返回 0，失败返回 -1
int call_llm_api(const char *user_text, char *out_reply, int max_len);

#endif