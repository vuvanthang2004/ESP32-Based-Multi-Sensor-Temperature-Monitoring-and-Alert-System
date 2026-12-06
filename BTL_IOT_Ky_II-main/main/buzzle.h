#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#define BUZZLE_GPIO 25
#define temp_threshold 35


void buzzle_init();
void buzzle_alert(void* pvParameters);