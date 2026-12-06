#include "app_ntc.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "nvs_flash.h"
#include "esp_log.h"   
#include "app_wifi.h"
#include "app_mqtt.h"
#include "app_display.h"
#include "buzzle.h"

static const char *TAG = "Main";
QueueHandle_t ntc_data_queue;
QueueHandle_t buzzle_cmd_queue;
void app_main(void)
{   
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);   
    ESP_LOGI (TAG, "NVS Flash initialized successfully");

    ntc_data_queue = xQueueCreate(10, sizeof(ntc_data_t));
    buzzle_cmd_queue = xQueueCreate(10, sizeof(int));
    if (ntc_data_queue == NULL || buzzle_cmd_queue == NULL) {
        ESP_LOGE(TAG, "Failed to create queues");
        return;
    }
    ESP_LOGI(TAG, "Queues created successfully");
    app_wifi_init();
    ntc_init();
    oled_init();
    buzzle_init();
    xTaskCreate(ntc_task, "ntc_task", 4096, NULL, 5, NULL);
    xTaskCreate (buzzle_alert, "buzzle_task", 4096, NULL, 5, NULL); 
    xTaskCreate(mqtt_task, "mqtt_task", 8192, NULL, 5, NULL);
    xTaskCreate(display_task, "display_task", 4096, NULL, 5, NULL);

    ESP_LOGI (TAG, "Application started successfully");    
}
