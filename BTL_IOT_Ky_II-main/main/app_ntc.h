#ifndef APP_NTC_H
#define APP_NTC_H

#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    float temperature1;
    float temperature2;
    float temperature3;
} ntc_data_t;
void ntc_init(void);
float ntc_read_temperature(int channel);
void ntc_task(void *pvParameters);
#ifdef __cplusplus
}
#endif

#endif