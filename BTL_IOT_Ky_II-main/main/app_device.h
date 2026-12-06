#pragma once 

#ifndef APP_DEVICE_H
#define APP_DEVICE_H
#include <esp_mac.h>
#include <stdio.h>
#include <string.h>

void get_device_id(char *device_id, size_t max_len);
#endif // APP_DEVICE_H