idf_component_register(SRCS "main.c"
                            "app_wifi.c"
                            "app_ntc.c" 
                            "app_device.c"
                            "app_mqtt.c"
                            "app_display.c"
                            "buzzle.c"
                       PRIV_REQUIRES spi_flash
                                     esp_wifi
                                     mqtt
                                     esp_event
                                     driver
                                     nvs_flash
                                     ssd1306
                       INCLUDE_DIRS "")
