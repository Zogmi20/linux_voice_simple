#ifndef TTS_HTTP_H
#define TTS_HTTP_H

// 语音合成：传入文本，生成的 PCM 数据写入 pcm_buf
// 成功返回生成的 PCM 字节数，失败返回 -1
int baidu_tts_speak(const char *text, char *pcm_buf, int max_buf_size);

#endif