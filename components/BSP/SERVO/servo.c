#include "servo.h"

static const uint8_t servoGpio[SERVO_SUM] =
{
	GPIO_NUM_10,
	GPIO_NUM_11,
	GPIO_NUM_12,
	GPIO_NUM_13,
	GPIO_NUM_14,
	GPIO_NUM_15
};

void ledcInit()
{
	ledc_timer_config_t timerCfg = 
	{
		.speed_mode = LEDC_LOW_SPEED_MODE,
		.timer_num = LEDC_TIMER,
		.duty_resolution = LEDC_RESOLUTION,
		.freq_hz = LEDC_FREQ,
		.clk_cfg = LEDC_AUTO_CLK,
	};
	ledc_timer_config(&timerCfg);

	for (int i = 0; i < SERVO_SUM; i++)
	{
		// 6个舵机分别使用0——5通道
		ledc_channel_config_t chCfg = 
		{
			.speed_mode = LEDC_LOW_SPEED_MODE,
			.channel = (ledc_channel_t)i,
			.timer_sel = LEDC_TIMER,
			.intr_type = LEDC_INTR_DISABLE,
			.gpio_num = servoGpio[i],
			.duty = 0,
		};
		ledc_channel_config(&chCfg);
	}
}

// 这里只做整数角度，单位为度
void setServoAngle(uint8_t index, uint8_t angle)
{
	if (angle > 180)
	{
		angle = 180;
	}
	// 高电平时长（500us~2500us）
	uint16_t highTime = (angle + 45) * 100 / 9;
	/* 高电平计数次数,1 << LEDC_RESOLUTION即计算2的LEDC_RESOLUTION次方，
	为最大计数次数	舵机要求PWM周期是20000us，highTime/20000为占空比 */
	uint32_t highCount = ((1ULL << LEDC_RESOLUTION) / 20000.0) * highTime;
	ledc_set_duty(LEDC_LOW_SPEED_MODE, (ledc_channel_t)index, highCount);
	ledc_update_duty(LEDC_LOW_SPEED_MODE, (ledc_channel_t)index);
}