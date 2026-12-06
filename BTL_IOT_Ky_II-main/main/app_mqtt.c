#include "app_mqtt.h"
#include "app_device.h"
#include "app_ntc.h"
static const char *TAG = "mqtt";


static char topic_sub_buzzle[64]; // Topic để subscribe lệnh điều khiển relay
static char topic_pub_ntc[64]; // Topic để publish dữ liệu temperature từ NTC
static char device_id[32]; // MAC address as string

extern QueueHandle_t ntc_data_queue;
extern QueueHandle_t buzzle_cmd_queue;
// Hàm log lỗi chi tiết khi có lỗi MQTT xảy ra
static void log_error_if_nonzero(const char *message, int error_code)
{
    if (error_code != 0) {
        ESP_LOGE(TAG, "Last error %s: 0x%x", message, error_code);
    }
}




static esp_mqtt_client_handle_t client = NULL;

// Publish dữ liệu telemetry lên MQTT
void mqtt_publish_temperature(ntc_data_t*data)
{
    if (data == NULL) return;

    char payload[128];

    snprintf(payload, sizeof(payload),
        "{\"temperature1\": %.2f, \"temperature2\": %.2f, \"temperature3\": %.2f}",
        data->temperature1, data->temperature2, data->temperature3 
        );

    esp_mqtt_client_publish(client, topic_pub_ntc, payload, 0, 1, 0); 
    // Gửi dữ liệu đi với QoS 1 (đảm bảo ít nhất 1 lần đến broker) hàm trả về msg_id, có thể dùng để theo dõi trạng thái publish trong event handler nếu cần
    ESP_LOGI(TAG, "Published telemetry ntc: %s", payload);
}


static void mqtt_event_handler(void *handler_args, esp_event_base_t base, int32_t event_id, void *event_data)
{

    esp_mqtt_event_handle_t event = event_data;
    esp_mqtt_client_handle_t client = event->client;
    int msg_id;
    switch ((esp_mqtt_event_id_t)event_id) {
    case MQTT_EVENT_CONNECTED:
        ESP_LOGI(TAG, "MQTT_EVENT_CONNECTED");
        // Đăng ký nhận lệnh điều khiển relay từ topic riêng của thiết bị
        msg_id = esp_mqtt_client_subscribe(client, topic_sub_buzzle, 1);
        ESP_LOGI(TAG, "Subscribed to command topic: %s, msg_id=%d", topic_sub_buzzle, msg_id);
        //esp_mqtt_client_publish(client, topic_pub_pzem, "Hello MQTT", 0, 1, 0); // Test publish sau khi kết nối
        break;
    case MQTT_EVENT_DISCONNECTED:
        ESP_LOGI(TAG, "MQTT_EVENT_DISCONNECTED");
        break;

    case MQTT_EVENT_SUBSCRIBED:
        ESP_LOGI(TAG, "MQTT_EVENT_SUBSCRIBED, msg_id=%d", event->msg_id);
        msg_id = esp_mqtt_client_publish(client, "/topic/qos0", "data", 0, 0, 0);
        ESP_LOGI(TAG, "sent publish successful, msg_id=%d", msg_id);
        break;
    case MQTT_EVENT_UNSUBSCRIBED:
        ESP_LOGI(TAG, "MQTT_EVENT_UNSUBSCRIBED, msg_id=%d", event->msg_id);
        break;
    case MQTT_EVENT_PUBLISHED:
        ESP_LOGI(TAG, "MQTT_EVENT_PUBLISHED, msg_id=%d", event->msg_id);
        break;
    case MQTT_EVENT_DATA:
        ESP_LOGI(TAG, "MQTT_EVENT_DATA");
        // printf("TOPIC=%.*s\r\n", event->topic_len, event->topic);
        // printf("DATA=%.*s\r\n", event->data_len, event->data);

        //Kiểm tra nếu là topic điều khiển còi
        if (strncmp(event->topic, topic_sub_buzzle, event->topic_len) == 0 && strlen(topic_sub_buzzle) == event->topic_len) {
            // payload điểu khiển có dạng {id:1, state:0}, payload được truyền vào queue trước khi xử lý trong task khác
            int cmd = atoi(event->data); // Chuyển payload thành số nguyên (giả sử payload là "1" hoặc "0")

            xQueueSend(buzzle_cmd_queue, &cmd, portMAX_DELAY); // Gửi lệnh điều khiển còi vào queue
        }
         break;
    case MQTT_EVENT_ERROR:
        ESP_LOGI(TAG, "MQTT_EVENT_ERROR");
        if (event->error_handle->error_type == MQTT_ERROR_TYPE_TCP_TRANSPORT) {
            log_error_if_nonzero("reported from esp-tls", event->error_handle->esp_tls_last_esp_err);
            log_error_if_nonzero("reported from tls stack", event->error_handle->esp_tls_stack_err);
            log_error_if_nonzero("captured as transport's socket errno",  event->error_handle->esp_transport_sock_errno);
            ESP_LOGI(TAG, "Last errno string (%s)", strerror(event->error_handle->esp_transport_sock_errno));

        }
        break;
    default:
        ESP_LOGI(TAG, "Other event id:%d", event->event_id);
        break;
    }
}

//Khởi tạo MQTT client, truyền queue điều khiển relay
void mqtt_app_start(const char *broker_uri, QueueHandle_t ntc_data_queue)
{
    get_device_id(device_id, sizeof(device_id)); // Lấy device ID (MAC address) để tạo topic riêng
    ESP_LOGI(TAG, "Device ID: %s", device_id);


    snprintf(topic_sub_buzzle, sizeof(topic_sub_buzzle),
             TOPIC_SUB, device_id);
    
    snprintf(topic_pub_ntc, sizeof(topic_pub_ntc),
             TOPIC_PUB, device_id);

     ESP_LOGI(TAG, "SUB topic: %s", topic_sub_buzzle);
    ESP_LOGI(TAG, "PUB topic: %s", topic_pub_ntc);
    esp_mqtt_client_config_t mqtt_cfg = {
        .broker.address.uri = broker_uri,
        .credentials.username = USER_NAME,
        .credentials.authentication.password = PASSWORD,
        .broker.verification.crt_bundle_attach = esp_crt_bundle_attach, // Sử dụng certificate bundle tích hợp sẵn của ESP-IDF để xác thực broker nếu cần (chỉ cần nếu broker dùng TLS)
    };

    client = esp_mqtt_client_init(&mqtt_cfg);

    esp_mqtt_client_register_event(client, ESP_EVENT_ANY_ID, mqtt_event_handler, NULL);

    esp_mqtt_client_start(client);
}

//Task xử lý MQTT (có thể dùng để publish telemetry định kỳ nếu muốn)
void mqtt_task(void *pvParameters)
{
    ntc_data_t data;

    while (1) {

        if (xQueueReceive(ntc_data_queue, &data, portMAX_DELAY)) {


            mqtt_publish_temperature(&data);
            vTaskDelay(pdMS_TO_TICKS(5000)); // Delay 5 giây giữa các lần publish để tránh quá tải broker
        }
    }
}