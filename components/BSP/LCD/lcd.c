#include "lcd.h"

#include "smile.c"
LV_IMG_DECLARE(smile); 

// 刷新完成回调，告诉LVGL发送完毕
static bool lvglNotifyCb(esp_lcd_panel_io_handle_t panel_io, esp_lcd_panel_io_event_data_t *edata, void *user_ctx)
{
	lv_display_t *disp = (lv_display_t *)user_ctx;
	lv_display_flush_ready(disp);
	return false;
}

// LVGL刷新回调
static void lvgl_flush_cb(lv_display_t *disp, const lv_area_t *area, uint8_t *px_map)
{
    int x1 = area->x1;
    int y1 = area->y1;
    int x2 = area->x2;
    int y2 = area->y2;

    esp_lcd_panel_draw_bitmap(gc9a01_panel, x1, y1, x2 + 1, y2 + 1, (void *)px_map);
}

void gc9101Init()
{
	// 背光初始化
	gpio_config_t blCfg =
	{
		.pin_bit_mask = BIT(LCD_BL),
		.mode = GPIO_MODE_OUTPUT,
	};
	gpio_config(&blCfg);
	gpio_set_level(LCD_BL, 1);

	// SPI总线初始化
	spi_bus_config_t busCfg =
	{
        .sclk_io_num = LCD_CLK,
        .mosi_io_num = LCD_DIN,
        .miso_io_num = -1,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
		// GC9A01每个像素是16位深的，即2个字节，因此乘以2
        .max_transfer_sz = RESOLUTION_H * RESOLUTION_W * 2,
    };
	ESP_ERROR_CHECK(spi_bus_initialize(SPI2_HOST, &busCfg, SPI_DMA_CH_AUTO));
    
	// lvgl初始化
	static lv_display_t *disp;
	disp = lv_display_create(RESOLUTION_H, RESOLUTION_W);
    lv_display_set_flush_cb(disp, lvgl_flush_cb);

	// SPI 设备配置
    esp_lcd_panel_io_spi_config_t ioCfg =
	{
        .cs_gpio_num = LCD_CS,
        .dc_gpio_num = LCD_DC,
        .pclk_hz = CLKHZ,
        .lcd_cmd_bits = 8,
        .lcd_param_bits = 8,
        .spi_mode = 0,
        .trans_queue_depth = 10,
		.on_color_trans_done = lvglNotifyCb,
		.user_ctx = disp,
    };

    esp_lcd_panel_io_handle_t ioHandle;
    ESP_ERROR_CHECK(esp_lcd_new_panel_io_spi(SPI2_HOST, &ioCfg, &ioHandle));

	// GC9A01 驱动
    esp_lcd_panel_dev_config_t devCfg =
	{
        .reset_gpio_num = LCD_RST,
		.color_space = ESP_LCD_COLOR_SPACE_BGR,
        .bits_per_pixel = 16,
    };
    ESP_ERROR_CHECK(esp_lcd_new_panel_gc9a01(ioHandle, &devCfg, &gc9a01_panel));
    
	esp_lcd_panel_reset(gc9a01_panel);
    esp_lcd_panel_init(gc9a01_panel);
	esp_lcd_panel_invert_color(gc9a01_panel, true);
	esp_lcd_panel_mirror(gc9a01_panel, true, false);
    esp_lcd_panel_disp_on_off(gc9a01_panel, true);
	printf("GC9A01 init ok!\n");

	// 双缓冲
	lv_color_t *buf1 = heap_caps_malloc(RESOLUTION_H * 10 * sizeof(lv_color_t), MALLOC_CAP_SPIRAM);
    lv_color_t *buf2 = heap_caps_malloc(RESOLUTION_H * 10 * sizeof(lv_color_t), MALLOC_CAP_SPIRAM);
    lv_display_set_buffers(disp, buf1, buf2, RESOLUTION_H * 10, LV_DISPLAY_RENDER_MODE_PARTIAL);
}

void lvglTask(void *pv)
{
    while (1)
	{
        vTaskDelay(pdMS_TO_TICKS(10));
        lv_tick_inc(10);
        lv_task_handler();
    }
}

void createUi(void)
{
    lv_obj_t *scr = lv_screen_active();
    lv_obj_set_style_bg_color(scr, lv_color_hex(0x101010), 0);

    // 爱心
    lv_obj_t *heart = lv_label_create(scr);
    lv_label_set_text(heart, "\u2665");
    lv_obj_set_style_text_color(heart, lv_color_hex(0xFF69B4), 0);
    lv_obj_set_style_text_font(heart, &lv_font_montserrat_30, 0);
    lv_obj_align(heart, LV_ALIGN_TOP_MID, 0, 30);

    // 标题
    lv_obj_t *title = lv_label_create(scr);
    lv_label_set_text(title, "官方GC9A01 + LVGL");
    lv_obj_set_style_text_color(title, lv_color_hex(0xFFFFFF), 0);
    lv_obj_align(title, LV_ALIGN_CENTER, 0, -20);

    // 圆形按钮
    lv_obj_t *btn = lv_button_create(scr);
    lv_obj_set_size(btn, 90, 90);
    lv_obj_align(btn, LV_ALIGN_CENTER, 0, 40);
    lv_obj_set_style_radius(btn, 45, 0);
    lv_obj_set_style_bg_color(btn, lv_color_hex(0xFF4A80), 0);

    lv_obj_t *lab = lv_label_create(btn);
    lv_label_set_text(lab, "ON");
    lv_obj_center(lab);
}

// 显示本地图片（全屏居中）
void showImage(void)
{
    // 1. 创建图片对象
    lv_obj_t * img = lv_image_create(lv_scr_act());
    
    // 2. 设置图片源（本地C数组）
    lv_image_set_src(img, &smile);  // 就是你下载的.c文件里的变量名
    
    // 3. 居中（圆形屏必须）
    lv_obj_align(img, LV_ALIGN_CENTER, 0, 0);
}