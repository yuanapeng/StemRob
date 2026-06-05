#include "tts.h"

static esp_websocket_client_handle_t ttsClient = NULL;
static EventGroupHandle_t ttsEventGroup;

const int TTS_CONNECTED_BIT = BIT0;
const int TTS_DATA_RECEIVED_BIT = BIT1;
const int TTS_CLOSE_BIT = BIT2;

const uint8_t header[] = {0x11, 0x10, 0x10, 0x00};

#include "cJSON.h"

void parseTtsRet(const char *json)
{
    cJSON *root = cJSON_Parse(json);
    if (root == NULL || json == NULL)
	{
        return;
    }

	// 1.解析code字段
    cJSON *codeItem = cJSON_GetObjectItem(root, "code");
	int code = codeItem->valueint;
	printf("\ncode: %d\n", code);
	if (code != 3000)
	{
		printf("\nres error: %d\n", code);
		cJSON_Delete(root);
		return;
	}

	// 2.解析sequence字段
	cJSON *sequnenceItem = cJSON_GetObjectItem(root, "sequence");
	int sequence = sequnenceItem->valueint;
	printf("\nsequence: %d\n", sequence);
	// 解析结束sequence是负数
	if (sequence > 0)
	{
		cJSON_Delete(root);
		return;
	}

	// 3.解析data字段
	cJSON *dataItem = cJSON_GetObjectItem(root, "data");
	const char* audioBase64Str = dataItem->valuestring;
	if (audioBase64Str > 0)
	{
		size_t outLen = 0;
		// 这次解析只是为了算长度
		mbedtls_base64_decode(NULL, 0, &outLen,
            (const unsigned char *)audioBase64Str,
            strlen(audioBase64Str));
		if (outLen > 0)
		{
            unsigned char* pcm = malloc(outLen);
            if (pcm)
			{
            	if (mbedtls_base64_decode(pcm, outLen, &outLen,
                	(const unsigned char *)audioBase64Str, strlen(audioBase64Str)) == 0)
				{
        			play((char*)pcm, outLen);
                }
				else
				{
					ESP_LOGE("\nTTS", "Base64 decode failed\n");
				}
            	free(pcm);
			}
		}
	}
	cJSON_Delete(root);
}

static void ttsEventHandler(void *handler_args, esp_event_base_t base,
                              int32_t event_id, void *event_data)
{
	esp_websocket_event_data_t *e = (esp_websocket_event_data_t *)event_data;
    switch (event_id)
	{
        case WEBSOCKET_EVENT_CONNECTED:
			printf("TTS websocket 已连接\n");
            xEventGroupSetBits(ttsEventGroup, TTS_CONNECTED_BIT);
            break;
            
        case WEBSOCKET_EVENT_DATA:
			printf("\nop_code: %d\n", e->op_code);
			if (e->op_code == 1)
			{
				// ESP_LOG_BUFFER_HEX("TTS raw", e->data_ptr, (e->data_len > 32) ? 32 : e->data_len);
				// printf("\nret len: %d, json: %s\n", e->data_len, e->data_ptr + 8);
				// for (int i = 8; i < e->data_len; i++)
				// {
				// 	printf("%c", e->data_ptr[i]);
				// }
			}
			// 返回的是二进制数据
			else if (e->op_code == 2)
			{
				for (int i = 8; i < e->data_len; i++)
				{
					printf("%c", e->data_ptr[i]);
				}
				ESP_LOG_BUFFER_HEX("TTS raw", e->data_ptr, (e->data_len > 32) ? 32 : e->data_len);
				
				if (e->data_len == 8 && e->data_ptr[0] == 0x11)
				{
					// printf("\n第一帧,只有8个字节,不管\n");
				}
				if (e->data_len > 8)
				{
					if (e->data_ptr[0] == 0x11)
					{
						// uint32_t payloadLen = 0;
						// memcpy(&payloadLen, e->data_ptr + 4, 4);
						// payloadLen = ntohl(payloadLen);
						// char *pcm = (char *)e->data_ptr + 8;
						// play(pcm, payloadLen);
					}
					else
					{
						char *pcm = (char *)e->data_ptr;
						play(pcm, e->data_len);
					}
				}
			}
			else
			{
				printf("\nop_code: %d\n", e->op_code);
			}
            break;
        case WEBSOCKET_EVENT_CLOSED:
			printf("\nTTS websocket closed\n");
            xEventGroupSetBits(ttsEventGroup, TTS_CLOSE_BIT);
            break;
		case WEBSOCKET_EVENT_ERROR:
			printf("\nwebsocket error\n");
			xEventGroupSetBits(ttsEventGroup, TTS_CLOSE_BIT);
			break;
		case WEBSOCKET_EVENT_DISCONNECTED:
			printf("\nTTS websocket disconnect\n");
			xEventGroupClearBits(ttsEventGroup, TTS_CONNECTED_BIT);
			break;
		default:
            printf("\nUnhandled event: %d\n", event_id);
            break;
    }
}

void ttsWsInit()
{
	ttsEventGroup = xEventGroupCreate();
	if (ttsEventGroup == NULL)
	{
		printf("\n创建事件组失败\n");
	}

	char headers[256];
	snprintf(headers, sizeof(headers),
		"Authorization: Bearer; %s\r\n"
		"Accept-Charset: utf-8\r\n",
        ASR_TTS_TOKEN);
    // 1. 配置 WebSocket 连接
    esp_websocket_client_config_t wsCfg =
	{
		.headers = headers,
        .uri = TTS_URL,
		.skip_cert_common_name_check = true,
		.reconnect_timeout_ms = 10000,
		.network_timeout_ms = 10000,
    };
    ttsClient = esp_websocket_client_init(&wsCfg);
    esp_websocket_register_events(ttsClient, WEBSOCKET_EVENT_ANY, ttsEventHandler, NULL);
    esp_websocket_client_start(ttsClient);

    // 2. 等待连接建立
    xEventGroupWaitBits(ttsEventGroup, TTS_CONNECTED_BIT, pdFALSE, pdTRUE, pdMS_TO_TICKS(5000));
}

void generateUuid(char *uuid_str, size_t len)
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

// 4字节Header+4字节payloadLen+payload数据
void ttsSendReq(const char *inputText, const char *voiceType)
{
	char uuid[37];
	generateUuid(uuid, sizeof(uuid));
	char payload[1024];
    int payloadLen = snprintf(payload, sizeof(payload),
        "{"
        "\"app\":{"
        	"\"appid\":\"%s\","
        	"\"token\":\"%s\","
        	"\"cluster\":\"%s\""
        	"},"
        "\"user\":{"
        	"\"uid\":\"%s\""
        	"},"
        "\"audio\":{"
        	"\"voice_type\":\"%s\""
        	"},"
        "\"request\":{"
        	"\"reqid\":\"%s\","
        	"\"text\":\"%s\","
        	"\"operation\":\"submit\""
        	"}"
        "}",
        ASR_TTS_APPID, ASR_TTS_TOKEN, TTS_CLUSTER,
		"userId", "zh_female_xiaohe_uranus_bigtts", uuid, inputText);

	int totalLen = 4 + 4 + payloadLen;
	uint32_t payloadLenBig = htonl(payloadLen);
	uint8_t req[totalLen];
	memcpy(req, header, 4);
	memcpy(req + 4, &payloadLenBig, 4);
	memcpy(req + 8, payload, payloadLen);
	esp_websocket_client_send_bin(ttsClient, (char*)req, totalLen, portMAX_DELAY);
}