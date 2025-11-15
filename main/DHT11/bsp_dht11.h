#ifndef _BSP_DHT11_H_
#define _BSP_DHT11_H_
 
#include <stdio.h>
#include <inttypes.h>
#include "sdkconfig.h"
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_rom_sys.h"
#include "esp_timer.h"
 
#define uchar unsigned char
#define uint8 unsigned char
#define uint16 unsigned short

 /**************引脚修改此处****************/
#define GPIO_DHT11  7
/**************全局变量声明****************/
extern float Temp;
extern float Humi;
extern uchar ucharFLAG, uchartemp;
extern uchar ucharT_data_H, ucharT_data_L, ucharRH_data_H, ucharRH_data_L, ucharcheckdata;
extern uchar ucharT_data_H_temp, ucharT_data_L_temp, ucharRH_data_H_temp, ucharRH_data_L_temp, ucharcheckdata_temp;
extern uchar ucharcomdata;

void Delay_ms(uint16 ms);
void DHT11(void);   //温湿传感启动

#endif