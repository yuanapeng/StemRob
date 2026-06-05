#include "i2s.h"

static i2s_chan_handle_t tx_handle = NULL;
static i2s_chan_handle_t rx_handle = NULL;

// ===================== 麦克风初始化 =====================
void micInit(void)
{
    i2s_chan_config_t chanCfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
	chanCfg.auto_clear = true;
    chanCfg.dma_desc_num = 4;
    chanCfg.dma_frame_num = 1023;

    i2s_std_config_t stdCfg =
	{
        .clk_cfg = 
		{
			.sample_rate_hz = SAMPLE_RATE,
            .clk_src = I2S_CLK_SRC_DEFAULT,
            .mclk_multiple = I2S_MCLK_MULTIPLE_256,
		},
		.slot_cfg = 
		{
            .data_bit_width = I2S_DATA_BIT_WIDTH_32BIT,
			.slot_bit_width = I2S_SLOT_BIT_WIDTH_32BIT,
            .slot_mode = I2S_SLOT_MODE_MONO,
			.slot_mask = I2S_STD_SLOT_LEFT,
			.ws_width = 32,
            .bit_shift = true,
            .left_align = true,
			.big_endian = false,
			.ws_pol = false,
			.bit_order_lsb = false,
        },
        .gpio_cfg =
		{
            .bclk = MICSCK,
            .ws = MICWS,
            .din = MICSD,
            .dout = I2S_GPIO_UNUSED,
            .mclk = I2S_GPIO_UNUSED,
			.invert_flags = 
			{
				.mclk_inv = false,
				.bclk_inv = false,
				.ws_inv = false,
			}
        },
    };

    ESP_ERROR_CHECK(i2s_new_channel(&chanCfg, NULL, &rx_handle));
    ESP_ERROR_CHECK(i2s_channel_init_std_mode(rx_handle, &stdCfg));
    ESP_ERROR_CHECK(i2s_channel_enable(rx_handle));

    printf("✅ INMP441 I2S 麦克风初始化完成\n");
}

// ===================== 喇叭初始化 =====================
void speakerInit(void)
{
	i2s_chan_config_t chan_cfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_1, I2S_ROLE_MASTER);
	
    i2s_std_config_t std_cfg =
	{
        .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(SPEAKER_RATA),
        .slot_cfg =
		{
			.data_bit_width = BIT_WIDTH,
            .slot_bit_width = I2S_SLOT_BIT_WIDTH_16BIT,
            .slot_mode = I2S_SLOT_MODE_MONO,
            .slot_mask = I2S_STD_SLOT_LEFT,
            .ws_width = 1,
            .ws_pol = false,
            .bit_shift = true,
		},
		.gpio_cfg =
		{
            .mclk = GPIO_NUM_NC,
            .bclk = I2S_BCLK,
            .ws   = I2S_LRCLK,
            .dout = I2S_SDA,
            .din  = GPIO_NUM_NC,
			.invert_flags =
			{
				.mclk_inv = false,
				.bclk_inv = false,
				.ws_inv   = false,
            },
        },
    };

    ESP_ERROR_CHECK(i2s_new_channel(&chan_cfg, &tx_handle, NULL));
    ESP_ERROR_CHECK(i2s_channel_init_std_mode(tx_handle, &std_cfg));
	ESP_ERROR_CHECK(i2s_channel_enable(tx_handle));
}

// 播音函数
void play(const char* data, size_t len)
{
    if (tx_handle && len > 0)
	{
        size_t bytes_written = 0;
        i2s_channel_write(tx_handle, data, len, &bytes_written, portMAX_DELAY);
    }
}

void playTest()
{
	// 一段脉冲波音频pcm
	const char pcm[] =
	{
    	0, 2000, 4000, 6000, 8000, 10000, 12000, 14000,
    	16000, 14000, 12000, 10000, 8000, 6000, 4000, 2000,
    	0, -2000, -4000, -6000, -8000, -10000, -12000, -14000,
    	-16000, -14000, -12000, -10000, -8000, -6000, -4000, -2000,
	};
	play(pcm, sizeof(pcm));
}

// 录音函数
void record(int16_t* micBuf, size_t* recordBytes)
{
	printf("\n开始录音\n");

	// 临时32位缓冲区
    int32_t *temp32 = (int32_t *)malloc(AUDIO_BUF_SIZE);

    i2s_channel_read(rx_handle, temp32, AUDIO_BUF_SIZE, recordBytes, 100 / portTICK_PERIOD_MS);
	
	if (*recordBytes == 0)
	{
		printf("\n没有声音\n");
		memset(micBuf, 0, AUDIO_BUF_SIZE * 2);
		return;
	}
	for (int i = 0; i < AUDIO_BUF_SIZE; i++)
	{
		micBuf[i] = (int16_t)(temp32[i] >> 16);
	}
	
	printf("\n录音结束, readBytes: %d\n", *recordBytes);
}

// 测试麦克风是否录入声音
bool mic_test_record(uint16_t test_ms)
{
    int total = 0;
    int32_t micBuf;
    size_t read_len;

    uint32_t samples = (SAMPLE_RATE * test_ms) / 1000;

    printf("Mic testing: recording %d ms...\n", test_ms);

    for (int i = 0; i < samples; i++)
	{
        i2s_channel_read(rx_handle, &micBuf, sizeof(micBuf), &read_len, pdMS_TO_TICKS(100));
		if (i > 190 && i < 200)
		{
			printf("\n原始数据为;0x%08x, %d\n", micBuf, micBuf);
		}
		
		micBuf = (int32_t)(micBuf >> 16);
		if (i > 190 && i < 200)
		{
			printf("\nmicBuf: %d\n", micBuf);
		}
        total += llabs(micBuf);
    }

    printf("Mic total energy: %d\n", total);

    // 能量大于阈值说明有声音
    return total > 5000;
}