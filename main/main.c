#include "led.h"
#include "key.h"
#include "uart.h"
#include "servo.h"
#include "lcd.h"
#include "i2s.h"
#include "wifi.h"
#include "ai.h"

void app_main(void)
{
	/* wifi和led都会用到RMT驱动，会冲突，要保证wifi优先级，
	led的初始化一定要放在wifi初始化的后面,让led自动选择RMT的通道*/
	wifi_smartconfig_sta();
	
	keyInit();
	uartInit();
	ledcInit();
	ledInit();
	micInit();
    speakerInit();

	// lv_init();            // 初始化LVGL
    // gc9101Init();   // 初始化屏幕
    // createUi();          // 创建界面
	// xTaskCreate(lvglTask, "lvgl", 4096, NULL, 5, NULL);
	// lv_obj_t *label = lv_label_create(lv_scr_act());
	// lv_label_set_text(label, MY_SYMBOL_SMILE " 笑脸");

	printf("\ninit ok!\n");

	// setAllLedOff();
	// transformAllLedColor();
	// breatheAllLedColor();
	// setAllLedQueue();
	
	// setServoAngle(0, 0);

	breatheAllLedColor();
	// if (mic_test_record(100))
	// {
	// 	printf("=== mic is OK ===\n");
	// }
	// else
	// {
	// 	printf("=== mic is error ===\n");
	// }
	// playTest();
    while (1)
	{
		dataPro();
		vTaskDelay(300);
    }
}