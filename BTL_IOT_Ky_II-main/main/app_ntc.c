#include "app_ntc.h"
#include <math.h>
#include "driver/adc.h"
#include "esp_log.h"
#include "buzzle.h"

#define TAG "NTC"
extern QueueHandle_t ntc_data_queue;
extern QueueHandle_t buzzle_cmd_queue; // Khai báo extern để sử dụng queue từ main.c
// ==== CONFIG giống Arduino ====
#define NTC_CHANNEL1 ADC1_CHANNEL_6   // NTC1 GPIO34 = ADC1_CHANNEL_6
#define NTC_CHANNEL2 ADC1_CHANNEL_7   // NTC2 GPIO35 = ADC1_CHANNEL_7
#define NTC_CHANNEL3 ADC1_CHANNEL_0   // NTC3 GPIO36 = ADC1_CHANNEL_0


#define VCC 3.3
#define ADC_MAX 4095.0

#define R_FIXED 10000.0

#define BETA 3950.07
#define T0 298.15
#define R0 10000.0

// ==============================

void ntc_init(void)
{
    adc1_config_width(ADC_WIDTH_BIT_12);
    adc1_config_channel_atten(NTC_CHANNEL1, ADC_ATTEN_DB_11);
    adc1_config_channel_atten(NTC_CHANNEL2, ADC_ATTEN_DB_11);
    adc1_config_channel_atten(NTC_CHANNEL3, ADC_ATTEN_DB_11);
}

float ntc_read_temperature(int channel)
{
    int adc = adc1_get_raw(channel);
    float voltage = adc * VCC / ADC_MAX;

    // Tránh chia cho 0
    if (voltage <= 0.0 || voltage >= VCC) {
        ESP_LOGW(TAG, "Invalid voltage: %f", voltage);
        return -1000; // lỗi
    }

    float Rntc = R_FIXED * voltage / (VCC - voltage);

    float tempK = 1.0 / ((1.0 / T0) + log(Rntc / R0) / BETA);
    float tempC = tempK - 273.15;

    ESP_LOGI(TAG, "ADC: %d | V: %.3f | R: %.2f | Temp: %.2f C",
             adc, voltage, Rntc, tempC);

    return tempC;
}
void ntc_task(void *pvParameters)
{
    while (1) {
        
        ntc_data_t data;
        data.temperature1 = ntc_read_temperature(NTC_CHANNEL1);
        data.temperature2 = ntc_read_temperature(NTC_CHANNEL2);
        data.temperature3 = ntc_read_temperature(NTC_CHANNEL3);
        if (data.temperature1 > temp_threshold || data.temperature2 > temp_threshold || data.temperature3 > temp_threshold) {
            int alert_signal = 1; // Giá trị bất kỳ để kích hoạt buzzle
            xQueueSend(buzzle_cmd_queue, &alert_signal, portMAX_DELAY);
            ESP_LOGI(TAG, "Temperature threshold exceeded! Alert signal sent to buzzle.");
        }

        ESP_LOGI("TAG", "Temp1: %.2f C, Temp2: %.2f C, Temp3: %.2f C", data.temperature1, data.temperature2, data.temperature3);
        // Gửi dữ liệu nhiệt độ vào queue để MQTT task publish
        xQueueSend(ntc_data_queue, &data, portMAX_DELAY);
        vTaskDelay(pdMS_TO_TICKS(5000)); // Đọc nhiệt độ mỗi 5 giây
    }
}