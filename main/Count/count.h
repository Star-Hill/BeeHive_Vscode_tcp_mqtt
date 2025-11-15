#ifndef COUNT_H
#define COUNT_H

#include "driver/gpio.h"
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define NUM_CHANNELS 6

// IO 引脚数组（外部可访问）
extern const gpio_num_t channels[NUM_CHANNELS];

// 每个通道的计数（外部可访问）
extern volatile uint32_t channel_counts[NUM_CHANNELS];
extern volatile uint32_t total_count;

// 初始化 GPIO 通道
void gpio_init_channels(void);

#ifdef __cplusplus
}
#endif

#endif // COUNT_H
