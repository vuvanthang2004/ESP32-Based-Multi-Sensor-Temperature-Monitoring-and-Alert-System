#include "buzzle.h"

#include "driver/gpio.h"
#include "esp_log.h"

static const char *TAG = "Buzzle";
extern QueueHandle_t buzzle_cmd_queue; // Khai báo extern để sử dụng queue từ main.c
void buzzle_init()
{
    gpio_config_t io_conf = {
        .intr_type = GPIO_INTR_DISABLE,
        .mode = GPIO_MODE_OUTPUT,
        .pin_bit_mask = (1ULL << BUZZLE_GPIO),
        .pull_down_en = 0,
        .pull_up_en = 0
    };
    gpio_config(&io_conf);
    gpio_set_level(BUZZLE_GPIO, 0); // Tắt buzzle lúc khởi động
}

void buzzle_alert(void* pvParameters)
{
    while(1){
        int alert_signal;
        if(xQueueReceive(buzzle_cmd_queue, &alert_signal, portMAX_DELAY) == pdTRUE) {
            ESP_LOGI(TAG, "Buzzle alert triggered!");
            // Bật buzzle trong 1 giây
            gpio_set_level(BUZZLE_GPIO, 1);
            vTaskDelay(pdMS_TO_TICKS(1000));
            gpio_set_level(BUZZLE_GPIO, 0);
        }
    }
}