#include "key.h"

void keyInit(void)
{
	gpio_config_t gpio_init_strut = { 0 };
	gpio_init_strut.intr_type = GPIO_INTR_DISABLE;
	gpio_init_strut.mode = GPIO_MODE_INPUT;
	gpio_init_strut.pull_up_en = GPIO_PULLUP_ENABLE;
	gpio_init_strut.pull_down_en = GPIO_PULLDOWN_DISABLE;
	gpio_init_strut.pin_bit_mask = 1ull << BOOT_GPIO_PIN;
	gpio_config(&gpio_init_strut);
}

// 返回值:0表示抬起,1表示按下
bool keyScan()
{
	return !(gpio_get_level(BOOT_GPIO_PIN));
}

// bool keyScan(void)
// {
//     static bool lastState = true;
//     static bool stableState = true;
//     static uint32_t debounce_tick = 0;

//     // gpio状态：未按下是1，按下是0
//     bool raw = gpio_get_level(BOOT_GPIO_PIN);

//     if (raw != lastState)
//     {
//         debounce_tick = xTaskGetTickCount();
//         lastState = raw;
//     }

//     if (xTaskGetTickCount() - debounce_tick > pdMS_TO_TICKS(20))
//     {
//         stableState = raw;
//     }

//     return !stableState;
// }