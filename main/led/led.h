#ifndef LED_H
#define LED_H

#include <stdbool.h>

typedef enum {
    LED_OFF = 0,
    LED_ON,
    LED_BLINK_FAST,
    LED_BLINK_SLOW
} led_state_t;

// 初始化 LED
void led_init(void);

// 设置 LED 状态
void led_set_state(led_state_t state);

void led_task_start(void);

#endif
