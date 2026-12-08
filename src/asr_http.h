#ifndef ASR_HTTP_H
#define ASR_HTTP_H

// 语音识别：传入 PCM 数据和大小，识别结果写入 out_text
// 成功返回 0，失败返回 -1
int baidu_asr_recog(const char *pcm_data, int pcm_len, char *out_text, int max_len);

#endif