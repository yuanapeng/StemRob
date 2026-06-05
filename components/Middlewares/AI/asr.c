#include "asr.h"

esp_websocket_client_handle_t wsClient = NULL;
static char asrRetText[1024] = {0};
static bool isCfgOk = false;
static bool isAudioOk = false;
static bool isEndOk = false;
static bool isWsClosed = true;
static bool isWsConnct = false;
const uint8_t cfgHeader[] = {0x11, 0x10, 0x10, 0x00};
const uint8_t audioHeader[] = {0x11, 0x20, 0x10, 0x00};
const uint8_t endHeader[] = {0x11, 0x22, 0x00, 0x00};

// 小端转大端（ESP32默认小端，必须转！）
uint32_t htonl(uint32_t hostlong)
{
    return ((hostlong & 0xFF000000) >> 24) |
           ((hostlong & 0x00FF0000) >> 8) |
           ((hostlong & 0x0000FF00) << 8) |
           ((hostlong & 0x000000FF) << 24);
}

void generate_uuid(char *uuid_str, size_t len)
{
    uint8_t raw[16];
    
    // 使用ESP32硬件随机数生成器填充16字节
    esp_fill_random(raw, sizeof(raw));
    
    // 设置版本号 (4) 和变体 (RFC 4122)
    // version 4: 第7字节的高4位设为 0100
    raw[6] = (raw[6] & 0x0f) | 0x40;
    // variant: 第9字节的高2位设为 10
    raw[8] = (raw[8] & 0x3f) | 0x80;
    
    // 格式化为标准的 UUID 字符串: xxxxxxxx-xxxx-xxxx-xxxx-xxxxxxxxxxxx
    snprintf(uuid_str, len,
        "%02x%02x%02x%02x-%02x%02x-%02x%02x-%02x%02x-%02x%02x%02x%02x%02x%02x",
        raw[0], raw[1], raw[2], raw[3],
        raw[4], raw[5],
        raw[6], raw[7],
        raw[8], raw[9],
        raw[10], raw[11], raw[12], raw[13], raw[14], raw[15]);
}

// 1 发送配置帧
void sendCfg(void)
{
    if (!wsClient)
	{
		return;
	}

	// 每次发送配置帧前都把状态清零
	isCfgOk = false;
	isAudioOk = false;
	isEndOk = false;

	char uuid[37];
	generate_uuid(uuid, sizeof(uuid));
	char config[512] = { 0 };
    snprintf(config, sizeof(config),
        "{"
            "\"app\":{"
                "\"appid\":\"%s\","
                "\"token\":\"%s\","
                "\"cluster\":\"%s\""
            "},"
            "\"user\":{"
                "\"uid\":\"esp32s3_001\","
                "\"device\":\"esp32s3\","
                "\"platform\":\"ESP-IDF\""
            "},"
            "\"audio\":{"
                "\"format\":\"raw\","
                "\"codec\":\"raw\","
                "\"rate\":16000,"
                "\"bits\":16,"
                "\"channel\":1"
            "},"
            "\"request\":{"
                "\"reqid\":\"%s\","
                "\"sequence\":1,"
                "\"nbest\":1,"
                "\"vad_signal\":true,"
                "\"vad_silence_time\":\"800\""
            "}"
        "}",
        ASR_TTS_APPID,
        ASR_TTS_TOKEN,
        ASR_CLUSTER,
		uuid
    );
	int payloadLen = strlen(config);
	uint32_t payloadLenBig = htonl(payloadLen);
	int totalLen = 4 + 4 + payloadLen;
    uint8_t buf[totalLen];
    memcpy(buf, cfgHeader, 4);
	memcpy(buf + 4, &payloadLenBig, 4);
    memcpy(buf + 8, config, payloadLen);

    esp_websocket_client_send_bin(wsClient, (char*)buf, totalLen, portMAX_DELAY);
	printf("\nASR 已发送配置帧\n");
}

// 2 发送音频帧
void sendAudio(int16_t *micBuf, size_t recordBytes)
{
    if (!wsClient || !recordBytes)
	{
        return;
	}

    uint32_t payload_be = htonl(recordBytes);
    uint8_t *packet = (uint8_t *)malloc(8 + recordBytes);

    memcpy(packet, audioHeader, 4);
    memcpy(packet + 4, &payload_be, 4);
    memcpy(packet + 8, micBuf, recordBytes);

    esp_websocket_client_send_bin(wsClient, (char*)packet, 8+recordBytes, portMAX_DELAY);
	printf("\n📤 已发送音频帧: %d bytes\n", recordBytes);
}

// 3.发送结束帧
void sendEnd(void)
{
	// 结束帧 = 8字节头 + 0字节数据
    uint32_t payload_be = htonl(0);  
    uint8_t packet[8];

    memcpy(packet, endHeader, 4);
    memcpy(packet + 4, &payload_be, 4);

    // 发送！
    esp_websocket_client_send_bin(wsClient, (char *)packet, 8, portMAX_DELAY);
    printf("\n✅ 已发送结束帧\n");
}


// 解析错误码code字段
static uint16_t parseCode(const char* returnData)
{
	char* pos = strstr(returnData + 8, "\"code\":");
	if (!pos)
	{
        return 0;
    }
	// "code": 占7个字符
	return atoi(pos + 7);
}

static int16_t parseSequence(const char* returnData)
{
	char* pos = strstr(returnData + 8, "\"sequence\":");
	if (!pos)
	{
        return 0;
    }
	// "sequence": 占11个字符
	return atoi(pos + 11);
}

// 解析text字段
void parseText(const char *returnData)
{
	// 新一轮解析时先把字符数组清空
	memset(asrRetText, 0, sizeof(asrRetText));

	char* startPos = strstr(returnData + 8, "\"text\":\"");
	if (!startPos)
	{
		return;
	}
	
	// "text":"是8个字符
	startPos += 8;

	char* endPos = strstr(startPos, "\"");
	if (!endPos)
	{
		return;
	}
	uint16_t textLen = endPos - startPos;
	strncpy(asrRetText, startPos, textLen);
	printf("\nparse text: %s\n", asrRetText);
}

// websocket事件回调
static void ws_event_handler(void *arg, esp_event_base_t base, int32_t event_id, void *data)
{
    esp_websocket_event_data_t *e = data;

    switch (event_id)
	{
        case WEBSOCKET_EVENT_CONNECTED:
			isWsClosed = false;
			isWsConnct = true;
            printf("\nWebSocket 已连接\n");
            break;

        case WEBSOCKET_EVENT_DATA:
            if (e->data_len > 8)
			{
				printf("\nasr ret json: %s\n", e->data_ptr + 8);
				uint16_t code  = parseCode(e->data_ptr);
				int16_t sequence = parseSequence(e->data_ptr);
				printf("\ncode: %d, sequence: %d\n", code, sequence);

				if (code == 1000)
				{
					if (sequence == 1)
					{
						// 1.配置帧已被接收
						isCfgOk = true;
					}
					else if (sequence > 1)
					{
						// 2.音频帧已被接收
						isAudioOk = true;
						parseText((const char *)e->data_ptr);
					}
					else if (sequence < 0)
					{
						// 3.结束帧已被接收
						isEndOk = true;
					}
					else
					{
						printf("\nsequece: %d\n", sequence);
					}
				}
            }
            break;

        case WEBSOCKET_EVENT_DISCONNECTED:
			isWsClosed = true;
			isWsConnct = false;
			isCfgOk = false;
			isAudioOk = false;
			isEndOk = false;
            printf("\n🔌 WebSocket 断开\n");
            break;
		case WEBSOCKET_EVENT_CLOSED:
			isWsClosed = true;
			isWsConnct = false;
			printf("\nwebsocket is closed\n");
			break;
        case WEBSOCKET_EVENT_ERROR:
			isWsClosed = true;
			isWsConnct = false;
			isCfgOk = false;
			isAudioOk = false;
			isEndOk = false;
            printf("\n⚠️ WebSocket 错误\n");
            break;
    }
}

void asrWebsocketInit(void)
{
	char connect_id[37];
	char websocketConnectHeader[256];
	
	generate_uuid(connect_id, sizeof(connect_id));
    snprintf(websocketConnectHeader, sizeof(websocketConnectHeader),
		"Authorization: Bearer; %s\r\n"
        "X-Api-Request-Id: %s\r\n",
        ASR_TTS_TOKEN, connect_id);

    esp_websocket_client_config_t ws_cfg =
	{
		.headers = websocketConnectHeader,
        .uri = ASR_URL,
        .reconnect_timeout_ms = 10000,
		.network_timeout_ms = 10000,
        .skip_cert_common_name_check = true,
    };

    wsClient = esp_websocket_client_init(&ws_cfg);
    esp_websocket_register_events(wsClient, WEBSOCKET_EVENT_ANY, ws_event_handler, NULL);
    esp_websocket_client_start(wsClient);
}

void disconnectWs()
{
	esp_websocket_client_close(wsClient, pdMS_TO_TICKS(5000));
	while (isWsClosed)
	{
		esp_websocket_client_destroy(wsClient);
    	wsClient = NULL;
		break;
	}
}

bool getCfgState()
{
	return isCfgOk;
}

bool getAudioState()
{
	return isAudioOk;
}

bool getEndState()
{
	return isEndOk;
}

char* getAsrRetText()
{
	return asrRetText;
}

bool getWsConnectState()
{
	return isWsConnct;
}