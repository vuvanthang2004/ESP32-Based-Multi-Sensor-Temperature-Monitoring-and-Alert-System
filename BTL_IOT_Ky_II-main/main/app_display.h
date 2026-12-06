#ifndef APP_OLED_H
#define APP_OLED_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include "app_ntc.h"    
void oled_init(void);
void oled_display(float t1, float t2, float t3);
void display_task(void *pvParameters);

#ifdef __cplusplus
}
#endif

#endif // APP_OLED_H