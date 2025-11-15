idf_component_register(SRCS "app_main.c"
                            "DHT11/bsp_dht11.c"
                            "Count/count.c"
                            #下面是AP配网写NVS需要的代码
                            "softap/softap.c"
                            "wifi_softap_web/wifi_softap.c"
                            "led/led.c"
                            "button/button.c"

                    PRIV_REQUIRES mqtt nvs_flash esp_netif json driver esp_wifi esp_http_server

                    INCLUDE_DIRS "."
                                 "DHT11"
                                 "Count"
                                 
                                 "softap"
                                 "wifi_softap_web"
                                 "led"
                                 "button"
                                 
                    )
