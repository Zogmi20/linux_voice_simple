include config.mk

# 所有源码
SRC_FILES := src/main.c \
             src/audio_hal/audio_hal.c \
             src/common/log.c \
             src/common/utils.c \
             src/common/cjson_wrap.c \
             src/asr_http.c \
             src/llm_http.c \
             src/tts_http.c

$(TEST_RECORD): $(TEST_RECORD_OBJ) \
                $(BUILD_DIR)/src/audio_hal/audio_hal.o \
                $(BUILD_DIR)/src/common/log.o \
                $(BUILD_DIR)/src/common/utils.o
	$(CC) -o $@ $^ $(LDFLAGS) $(LIBS)

$(TEST_PLAY): $(TEST_PLAY_OBJ) \
              $(BUILD_DIR)/src/audio_hal/audio_hal.o \
              $(BUILD_DIR)/src/common/log.o \
              $(BUILD_DIR)/src/common/utils.o
	$(CC) -o $@ $^ $(LDFLAGS) $(LIBS)

$(TEST_HTTP): $(TEST_HTTP_OBJ) \
              $(BUILD_DIR)/src/asr_http.o \
              $(BUILD_DIR)/src/common/cjson_wrap.o \
              $(BUILD_DIR)/src/common/log.o \
              $(BUILD_DIR)/src/common/utils.o
	$(CC) -o $@ $^ $(LDFLAGS) $(LIBS)

# 测试程序源码
TEST_RECORD_SRC := src/test/test_record.c
TEST_PLAY_SRC   := src/test/test_play.c
TEST_HTTP_SRC   := src/test/test_http.c

# 目标
TARGET_APP := $(BUILD_DIR)/voice_app
TEST_RECORD := $(BUILD_DIR)/test_record
TEST_PLAY   := $(BUILD_DIR)/test_play
TEST_HTTP   := $(BUILD_DIR)/test_http

# 自动生成obj
OBJS := $(patsubst %.c, $(BUILD_DIR)/%.o, $(SRC_FILES))
TEST_RECORD_OBJ := $(patsubst %.c, $(BUILD_DIR)/%.o, $(TEST_RECORD_SRC))
TEST_PLAY_OBJ   := $(patsubst %.c, $(BUILD_DIR)/%.o, $(TEST_PLAY_SRC))
TEST_HTTP_OBJ   := $(patsubst %.c, $(BUILD_DIR)/%.o, $(TEST_HTTP_SRC))

# 主目标
all: $(TARGET_APP) $(TEST_RECORD) $(TEST_PLAY) $(TEST_HTTP)

# 主程序链接：需要全部库
$(TARGET_APP): $(OBJS)
	$(CC) -o $@ $^ $(LDFLAGS) -lasound -lcurl -lssl -lcrypto -lcjson

# test_record / test_play 只需要 ALSA
$(TEST_RECORD): $(TEST_RECORD_OBJ) \
                $(BUILD_DIR)/src/audio_hal/audio_hal.o \
                $(BUILD_DIR)/src/common/log.o \
                $(BUILD_DIR)/src/common/utils.o
	$(CC) -o $@ $^ $(LDFLAGS) -lasound

$(TEST_PLAY): $(TEST_PLAY_OBJ) \
              $(BUILD_DIR)/src/audio_hal/audio_hal.o \
              $(BUILD_DIR)/src/common/log.o \
              $(BUILD_DIR)/src/common/utils.o
	$(CC) -o $@ $^ $(LDFLAGS) -lasound

# test_http 需要 curl + cjson
$(TEST_HTTP): $(TEST_HTTP_OBJ) \
              $(BUILD_DIR)/src/asr_http.o \
              $(BUILD_DIR)/src/common/cjson_wrap.o \
              $(BUILD_DIR)/src/common/log.o \
              $(BUILD_DIR)/src/common/utils.o
	$(CC) -o $@ $^ $(LDFLAGS) -lcurl -lssl -lcrypto -lcjson
# 编译规则
$(BUILD_DIR)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

# 清理
clean:
	rm -rf $(BUILD_DIR)

.PHONY: all clean
