#ifndef __SERVO_H__
#define __SERVO_H__

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "driver/ledc.h"

#define SERVO_SUM 		6
#define LEDC_TIMER 		LEDC_TIMER_0
#define LEDC_FREQ		50
#define LEDC_RESOLUTION	LEDC_TIMER_14_BIT

void ledcInit(void);
void setServoAngle(uint8_t index, uint8_t angle);

#endif
