#include "llm.h"

char chunks[RET_TEXT_SIZE] = { 0 };
char llmRetText[RET_TEXT_SIZE] = { 0 };
size_t llmRetLen = 0;
bool isRetFinish = false;

// 从返回报文中取出content字段的内容
void getContent(const char* retChunk)
{
	char *startPos = retChunk;
	uint16_t textLen = 0;
	while (1)
	{
		startPos = strstr(startPos, "\"content\":\"");
		if (!startPos)
		{
			// printf("\n未找到content字段\n");
			return;
		}
		// "content":"是11个字符
		startPos += 11;
		char *endPos = strstr(startPos, "\"");
		if (!endPos)
		{
			// printf("\n未找到content的\"字段结束引号\n");
			return;
		}
		textLen = endPos - startPos;
		// 防止越界，并且在最后预留一位放'\0'
		if (textLen >= RET_TEXT_SIZE)
		{
			// printf("\n该片的content字段内容超过缓存大小,丢弃\n");
			textLen = RET_TEXT_SIZE - 1;
		}
		strncat(llmRetText, startPos, textLen);
		startPos = endPos;
	}
	llmRetText[textLen] = '\0';
}

// HTTP 回调
static esp_err_t htttEventCb(esp_http_client_event_t *evt)
{
	// printf("\nevent_id %d\n", evt->event_id);
	switch (evt->event_id)
	{
		case HTTP_EVENT_ON_CONNECTED:
			printf("\nhttp 已连接\n");
            break;
		case HTTP_EVENT_ON_DATA:
			if (evt->data == NULL || evt->data_len == 0)
			{
				printf("\n无数据,忽略\n");
				return ESP_OK;
			}

			strncat(chunks, evt->data, evt->data_len);
			// 如果找到，则是一段或者n段完整chunk
			if (strstr(chunks, "\n\n"))
			{
				getContent(chunks);
				memset(chunks, 0 , RET_TEXT_SIZE);
			}
			break;
		case HTTP_EVENT_ON_FINISH:
			isRetFinish = true;
			// printf("\nret finish! content: %s\n", llmRetText);
			break;
        case HTTP_EVENT_DISCONNECTED:
            printf("\nhttp 连接断开\n");
            break;
        default:
            break;
	}
	return ESP_OK;
}

// 调用豆包大模型
void callDoubaoLlm(const char *prompt)
{
	isRetFinish = false;
	llmRetLen = 0;
	memset(llmRetText, 0, sizeof(llmRetText));

    esp_http_client_config_t config =
	{
        .url = "https://ark.cn-beijing.volces.com/api/v3/chat/completions",
		.method = HTTP_METHOD_POST,
		.timeout_ms = 15000,
        .event_handler = htttEventCb,
		.cert_pem = NULL, 
		.skip_cert_common_name_check = false,
    };
	
	 esp_http_client_handle_t client = esp_http_client_init(&config);
    // 请求头
	esp_http_client_set_header(client, "Content-Type", "application/json");
	char auth[128];
    snprintf(auth, sizeof(auth), "Bearer %s", API_KEY);
	esp_http_client_set_header(client, "Authorization", auth);
	// 构建JSON请求体
    char jsonBody[1024];
    snprintf(jsonBody, sizeof(jsonBody),
        "{"
        "  \"model\": \"ep-20260413113014-cwtm7\","
        "  \"messages\": ["
        "    {\"role\": \"user\", \"content\": \"%s\"}"
        "  ],"
        "  \"stream\": true"
        "}", prompt);
    esp_http_client_set_post_field(client, jsonBody, strlen(jsonBody));

    // 执行请求
    esp_err_t err = esp_http_client_perform(client);
	if (err == ESP_OK)
	{
        int code = esp_http_client_get_status_code(client);
        printf("HTTP状态码: %d", code);
    }
	else
	{
        printf("请求失败: %s", esp_err_to_name(err));
    }
	esp_http_client_close(client);
    esp_http_client_cleanup(client);
}

bool getLlmState()
{
	return isRetFinish;
}

char* getLlmText()
{
	return llmRetText;
}