#pragma once    

#ifndef MQTT_H
#define MQTT_H

#include "app_device.h"
#include "esp_crt_bundle.h"
#include "esp_log.h"
#include "mqtt_client.h"
#include "esp_system.h" 
#include <string.h>
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "app_ntc.h"



#define BROKER_URI        "mqtts://782274f416d245908087c17ec897c286.s1.eu.hivemq.cloud:8883" // Đúng IP và port broker MQTT không SSL
#define TOPIC_PUB   "iot/%s/temperature"// topic telemetry, %s sẽ được thay bằng device_id
#define TOPIC_SUB   "iot/%s/buzzle_cmd" // topic để subscribe lệnh điều khiển relay, %s sẽ được thay bằng device_id
#define USER_NAME "IoT_Hoc_Ky_II"
#define PASSWORD "Phong2004@"

// Task xử lý MQTT
void mqtt_task(void *pvParameters);

// Hàm publish dữ liệu telemetry (điện năng)
void mqtt_publish_temperature( ntc_data_t *data);
void mqtt_app_start(const char *broker_uri, QueueHandle_t ntc_data_queue);
#endif // MQTT_H
