#ifndef __LCD_H__
#define __LCD_H__

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_gc9a01.h"
#include "lvgl.h"

#define		LCD_DIN		GPIO_NUM_16	// MOSI
#define		LCD_CLK		GPIO_NUM_17
#define		LCD_CS		GPIO_NUM_18	// 片选
#define		LCD_DC		GPIO_NUM_19	// 数据、命令
#define		LCD_RST		GPIO_NUM_20
#define		LCD_BL		GPIO_NUM_21	// 背光

#define		RESOLUTION_H	240
#define		RESOLUTION_W	240
#define		CLKHZ			(40 * 1000 * 1000)
#define 	MY_SYMBOL_SMILE "\xEF\x80\x83"

static esp_lcd_panel_handle_t gc9a01_panel;

void gc9101Init(void);
void lvglTask(void *pv);
void createUi(void);


#endif
