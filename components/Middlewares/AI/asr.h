#ifndef __ASR_H__
#define __ASR_H__

#include "i2s.h"
#include "esp_http_client.h"
#include "esp_websocket_client.h"

// ASR（语音识别），用websocket协议
#define ASR_URL       	"wss://openspeech.bytedance.com/api/v2/asr"
#define ASR_TTS_APPID   "3588337362"
#define ASR_TTS_TOKEN   "hF3i4TTkjisXfGNhF54EppWvKxUDWDyI"
#define ASR_CLUSTER 	"volcengine_input_common"

void asrWebsocketInit(void);
void disconnectWs(void);
void generate_uuid(char *uuid_str, size_t len);
void sendCfg(void);
void sendAudio(int16_t *micBuf, size_t recordBytes);
void sendEnd(void);
bool getCfgState(void);
bool getAudioState(void);
bool getEndState(void);
char* getAsrRetText(void);
bool getWsConnectState(void);

#endif