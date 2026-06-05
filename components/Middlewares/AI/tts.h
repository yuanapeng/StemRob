#ifndef __TTS_H__
#define __TTS_H__

#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_log_buffer.h"
#include "esp_websocket_client.h"
#include "cJSON.h"
#include "i2s.h"
#include "mbedtls/base64.h"

typedef enum
{
    StartConnection    = 1,
    FinishConnection   = 2,
    ConnectionStarted  = 50,
    ConnectionFailed   = 51,
	ConnectionFinished = 52,
    StartSession       = 100,
	CancelSession 	   = 101,
    FinishSession      = 102,
    SessionStarted     = 150,
	SessionCanceled    = 151,
    SessionFinished    = 152,
	SessionFailed      = 153,
    TaskRequest        = 200,
	TTSSentenceStart   = 350,
	TTSSentenceEnd     = 351,
    TTSResponse        = 352,
} EventType;

// 官方协议地址：https://www.volcengine.com/docs/6561/2228192?lang=zh
// TTS（语音合成）
// 这里API_KEY和LLM的不一样
#define TTS_API_KEY     "bdbb6fad-d708-4285-aa50-62fc1d37909d"
#define TTS_URL       	"wss://openspeech.bytedance.com/api/v1/tts/ws_binary"
#define TTS_CLUSTER      "volcano_tts"
#define ASR_TTS_APPID   "3588337362"
#define ASR_TTS_TOKEN   "hF3i4TTkjisXfGNhF54EppWvKxUDWDyI"

void ttsWsInit(void);
void ttsSendReq(const char *inputText, const char *voiceType);

#endif
