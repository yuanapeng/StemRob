#ifndef __I2S_H__
#define __I2S_H__

#include <math.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/i2s_std.h"

// INMP441麦克风
#define MICSCK        GPIO_NUM_4
#define MICWS         GPIO_NUM_5
#define MICSD         GPIO_NUM_7
#define AUDIO_BUF_SIZE  240000

// GPIO33~37 被明确标记为 “RESERVED（保留），不要用，会和WIFI干扰
// NS4168喇叭功放
#define I2S_LRCLK       GPIO_NUM_38
#define I2S_BCLK        GPIO_NUM_39
#define I2S_SDA        	GPIO_NUM_40
#define SPEAKER_RATA	24000

#define SAMPLE_RATE     16000
#define BIT_WIDTH       I2S_DATA_BIT_WIDTH_16BIT
#define CHANNEL         I2S_SLOT_MODE_MONO // 单声道
#define BUF_SIZE        1024

void speakerInit(void);
void micInit(void);
void play(const char* data, size_t len);
void playTest(void);
void record(int16_t* micBuf, size_t* recordBytes);
bool mic_test_record(uint16_t test_ms);
#endif