#include "app_wifi.h"



#define WIFI_MAX_RETRY 5

static const char *TAG = "wifi";
static int s_retry_num = 0;

extern QueueHandle_t ntc_data_queue; 
/* Event handler cho Wi-Fi và IP events */

static void event_handler(void* arg, esp_event_base_t event_base,
                                int32_t event_id, void* event_data)
{   
    // Xử lý sự kiện Wi-Fi và IP
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START) {
        esp_wifi_connect();
    }
    else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED) {
        if (s_retry_num < WIFI_MAX_RETRY) {
            esp_wifi_connect();
            s_retry_num++;
            ESP_LOGI(TAG, "Dang thu ket noi lai lan %d...", s_retry_num);
        } else {
            ESP_LOGI(TAG, "Khong the ket noi toi AP");
        }
        ESP_LOGI(TAG,"Ket noi toi AP that bai");
    }   
    else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t* event = (ip_event_got_ip_t*) event_data;
        ESP_LOGI(TAG, "Da nhan IP:" IPSTR, IP2STR(&event->ip_info.ip));
        s_retry_num = 0;
        
        
        //Thêm biến static để đảm bảo chỉ init MQTT 1 lần
        static bool is_mqtt_started = false; 
        if (!is_mqtt_started) {
            ESP_LOGI(TAG, "Co IP roi, bat dau ket noi MQTT lan dau tien...");
            mqtt_app_start(BROKER_URI, ntc_data_queue);
            is_mqtt_started = true;
        } else {
            ESP_LOGI(TAG, "Co IP lại, MQTT se tu dong reconnect, khong can init lai.");
        }
    }
}

void wifi_init_sta(void)
{
    //khởi tạo TCP/IP stack
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_sta();

    // cấu hình Wi-Fi 
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));


    // tạo event handler cho Wi-Fi và IP events
    esp_event_handler_instance_t instance_any_id;
    esp_event_handler_instance_t instance_got_ip;

    // Đăng ký event handler cho tất cả sự kiện Wi-Fi và sự kiện IP khi nhận được IP
    ESP_ERROR_CHECK(esp_event_handler_instance_register(WIFI_EVENT,
                                                        ESP_EVENT_ANY_ID,
                                                        &event_handler,
                                                        NULL,
                                                        &instance_any_id));

    ESP_ERROR_CHECK(esp_event_handler_instance_register(IP_EVENT,
                                                        IP_EVENT_STA_GOT_IP,
                                                        &event_handler,
                                                        NULL,
                                                        &instance_got_ip));


    //Cấu hình kết nối Wi-Fi với SSID và mật khẩu đã định nghĩa trong menuconfig                                                        
    wifi_config_t wifi_config = {
        .sta = {
            .ssid = ESP_WIFI_SSID,
            .password = ESP_WIFI_PASS,
            .threshold.authmode = WIFI_AUTH_WPA2_PSK,
        },
    };

    // Bắt đầu Wi-Fi ở chế độ station và kết nối với AP
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
    ESP_ERROR_CHECK(esp_wifi_start());

    ESP_LOGI(TAG, "wifi_init_sta finished.");
}

void app_wifi_init(void)
{
    ESP_LOGI(TAG, "ESP_WIFI_MODE_STA");
    wifi_init_sta();
}
