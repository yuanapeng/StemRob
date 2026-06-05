#include "led.h"

void ledInit()
{
	// 1. 配置 LED 灯带（核心：用 max_leds 定义灯珠数量）
    led_strip_config_t strip_config = 
	{
        .strip_gpio_num = LED_GPIO_NUM,
        .max_leds = LED_NUM,
        .led_model = LED_MODEL_WS2812,
        .color_component_format = LED_STRIP_COLOR_COMPONENT_FMT_GRB,
        .flags =
		{
            .invert_out = 0
        }
    };

	// 2. 配置 RMT 驱动（LED 灯带依赖 RMT 外设）
    led_strip_rmt_config_t rmt_config = 
	{
        .resolution_hz = 10 * 1000 * 1000, // 10MHz 时钟（WS2812 标准）
		.flags =
		{
            .with_dma = false  // 不使用 DMA（小数量灯珠默认即可）
        }
    };

    ESP_ERROR_CHECK(led_strip_new_rmt_device(&strip_config, &rmt_config, &led_strip));
    ESP_LOGI(TAG, "LED strip initialized successfully");
}

// 设置某一个灯的颜色
void setOneLedColor(uint8_t index, uint8_t r, uint8_t g, uint8_t b, uint8_t delay)
{
	led_strip_set_pixel(led_strip, index, r, g, b);
	led_strip_refresh(led_strip);
	vTaskDelay(pdMS_TO_TICKS(delay));
}

// 将24颗灯置为同一种颜色
void setAllLedColor(uint8_t r, uint8_t g, uint8_t b, uint32_t delay)
{
	for (int i = 0; i < LED_NUM; i++) 
	{
		led_strip_set_pixel(led_strip, i, r, g, b);
	}
	led_strip_refresh(led_strip);
	vTaskDelay(pdMS_TO_TICKS(delay));
}

void setAllLedRed()
{
	setAllLedColor(255, 0, 0, 10);
}

void setAllLedGreen()
{
	setAllLedColor(0, 255, 0, 10);
}

void setAllLedBlue()
{
	setAllLedColor(0, 0, 255, 10);
}

void setAllLedOff()
{
	// 全部熄灭
    led_strip_clear(led_strip);
}

// 24颗灯同步变换颜色
void transformAllLedColor()
{
	uint8_t times = 5;
	while (times--)
	{
		// 红色
		setAllLedColor(255, 0, 0, 400);
		// 橙色
		setAllLedColor(255, 165, 0, 400);
		// 黄色
		setAllLedColor(255, 255, 0, 400);
		// 绿色
		setAllLedColor(0, 255, 0, 400);
		// 青色
		setAllLedColor(0, 255, 255, 400);
		// 蓝色
		setAllLedColor(0, 0, 255, 400);
		// 紫色
		setAllLedColor(128, 0, 128, 400);
	}
	setAllLedOff();
}

// 呼吸灯
void breatheAllLedColor()
{
	uint8_t times = 5;
	int8_t dir = 1;
	uint8_t brightness = 0;
	while (1)
	{
		setAllLedColor(0, brightness, brightness, 5);
		brightness += dir;
		if (brightness >= 255)
		{
			dir = -1;
		}
		if (brightness <= 0)
		{
			dir = 1;
			if (--times <= 0)
			{
				break;
			}
		}
	}
	setAllLedOff();
}

// 跑马灯
void setAllLedQueue()
{
	// 跑一遍绿色
	for (int i = 0; i < LED_NUM; i++)
	{
		setOneLedColor(i, 0, 255, 0, 400);
		setAllLedOff();
	}
	// 跑一遍青色
	for (int i = 0; i < LED_NUM; i++)
	{
		setOneLedColor(i, 0, 255, 255, 400);
		setAllLedOff();
	}
	// 跑一遍紫色
	for (int i = 0; i < LED_NUM; i++)
	{
		setOneLedColor(i, 128, 0, 128, 400);
		setAllLedOff();
	}
}