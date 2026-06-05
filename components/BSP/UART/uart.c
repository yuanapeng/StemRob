#include "led.h"
#include "uart.h"
#include "protocol.h"

void uartInit()
{
	uart_config_t uartConfig = { 0 };
	uartConfig.baud_rate = BAUD;
	uartConfig.data_bits = UART_DATA_8_BITS;
	uartConfig.parity = UART_PARITY_DISABLE;
	uartConfig.stop_bits = UART_STOP_BITS_1;
	uartConfig.flow_ctrl = UART_HW_FLOWCTRL_DISABLE;
	uartConfig.rx_flow_ctrl_thresh = 122;
	uartConfig.source_clk = UART_SCLK_APB;
	uart_param_config(UART_NUM, &uartConfig);

	uart_set_pin(UART_NUM, UART_TX, UART_RX, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);
	uart_driver_install(UART_NUM, BUF_SIZE, BUF_SIZE, 20, NULL, 0);
}

// 接收字符串时，会出现自动在后面加\r\n的情况，需要过滤掉
void dataPro()
{
	uint16_t charNum = 0;
	uint16_t getLen = 0;
	char getChar = ' ';
	char getString[BUF_SIZE] = { 0 };
	while (uart_read_bytes(UART_NUM, &getChar, 1, 100) > 0)
	{
		if (getChar != '\r' && getChar != '\n')
		{
			getString[charNum] = getChar;
			if (charNum == 1022 || getString[charNum] == ']')
			{
				getString[charNum + 1] = '\0';
				getLen = charNum + 1;
				charNum = 0;
			}
			else
			{
				charNum++;
			}
		}
	}

	// for (int i = 0; i < getLen; i++)
	// {
	// 	printf("%c\n", getString[i]);
	// }

	if (!strcmp(getString, kaideng))
	{
		setAllLedRed();
	}
	else if ((!strcmp(getString, guandeng)))
	{
		setAllLedOff();
	}
	else if ((!strcmp(getString, shanshuodeng)))
	{
		transformAllLedColor();
	}
	else if ((!strcmp(getString, huxideng)))
	{
		breatheAllLedColor();
	}
	else if ((!strcmp(getString, paomadeng)))
	{
		setAllLedQueue();
	}
}