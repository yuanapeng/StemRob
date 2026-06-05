#ifndef __LED_H__
#define __LED_H__

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "led_strip.h"
#include "esp_log.h"

#define LED_GPIO_NUM    	48  // LED 数据引脚
#define LED_NUM         	24  // 灯珠数量

static const char *TAG = "LED_STRIP";
static led_strip_handle_t led_strip;

void ledInit(void);
void ledRed(void);
void ledGree(void);
void ledBlue(void);
void ledOff(void);
void setOneLedColor(uint8_t index, uint8_t r, uint8_t g, uint8_t b, uint8_t delay);
void setAllLedColor(uint8_t r, uint8_t g, uint8_t b, uint32_t delay);
void setAllLedRed(void);
void setAllLedGreen(void);
void setAllLedBlue(void);
void setAllLedOff(void);
void transformAllLedColor(void);
void breatheAllLedColor(void);
void setAllLedQueue(void);
#endif