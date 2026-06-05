#ifndef __WIFI_H__
#define __WIFI_H__

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs_flash.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "esp_smartconfig.h"
#include "esp_log.h"
#include "ping/ping_sock.h"
#include "lwip/inet.h"
#include "esp_http_client.h"
#include <netdb.h>
#include <stdio.h>
#include <string.h>
#include "ai.h"
#include "tts.h"

#define WIFI_TIMEOUT_MS 10000

void wifi_smartconfig_sta(void);
bool wifiTest(void);

#endif