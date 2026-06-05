#ifndef __LLM_H__
#define __LLM_H__

#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_http_client.h"

#define API_KEY        "01808a7c-7a4f-4739-af5b-1862256ec076"
#define ENDPOINT_ID    "ep-20260413113014-cwtm7"
#define RET_TEXT_SIZE 	8192

void callDoubaoLlm(const char *prompt);
bool getLlmState(void);
char* getLlmText(void);

#endif
