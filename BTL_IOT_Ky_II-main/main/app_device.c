#include "app_device.h"

void get_device_id(char *device_id, size_t max_len) {
    uint8_t mac[6];
    esp_read_mac(mac, ESP_MAC_WIFI_STA);
    snprintf(device_id, max_len, "sensor_%02X%02X%02X",
             mac[3], mac[4], mac[5]);
}