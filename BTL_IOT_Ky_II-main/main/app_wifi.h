#pragma once

#include <string.h>
#include <freertos/FreeRTOS.h>
#include <freertos/event_groups.h>
#include <freertos/task.h>
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_log.h"
    #include "nvs_flash.h"
#include "app_mqtt.h"



#define ESP_WIFI_SSID      "Gio May"
#define ESP_WIFI_PASS      "5633665A"
#define WIFI_MAX_RETRY 5


void app_wifi_init(void);
