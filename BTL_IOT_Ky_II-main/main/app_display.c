#include "app_display.h"
#include "ssd1306.h"
#include "esp_log.h"
#include <stdio.h>

static const char *TAG = "DISPLAY";
static SSD1306_t dev;
extern QueueHandle_t ntc_data_queue;
void oled_init(void)
{
    // dùng i2c của thư viện
    i2c_master_init(&dev, 21, 22, -1);

        ssd1306_init(&dev, 128, 64);
    ssd1306_clear_screen(&dev, false);

    ESP_LOGI(TAG, "OLED initialized");
}

void oled_temp_display(float t1, float t2, float t3)
{
    char line[32];

    ssd1306_clear_screen(&dev, false);

    snprintf(line, sizeof(line), "Temp1: %.2f C", t1);
    ssd1306_display_text(&dev, 0, line, strlen(line), false);

    snprintf(line, sizeof(line), "Temp2: %.2f C", t2);
    ssd1306_display_text(&dev, 1, line, strlen(line), false);

    snprintf(line, sizeof(line), "Temp3: %.2f C", t3);
    ssd1306_display_text(&dev, 2, line, strlen(line), false);
    ESP_LOGI(TAG, "OLED updated with temperatures: %.2f, %.2f, %.2f", t1, t2, t3);
}
void display_task(void *pvParameters)
{
    while (1) {
        ntc_data_t data;
        if (xQueueReceive(ntc_data_queue, &data, portMAX_DELAY) == pdTRUE) {
            oled_temp_display(data.temperature1, data.temperature2, data.temperature3);
        }
    }
}