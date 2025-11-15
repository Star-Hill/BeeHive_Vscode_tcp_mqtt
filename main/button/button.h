// button.h
#ifndef _BUTTON_H_
#define _BUTTON_H_

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

// 按键 GPIO
#define BUTTON_IO 10
#define BUTTON_LONG_PRESS_MS 3000   // 长按 3 秒

// 回调类型：长按 3 秒触发
typedef void (*button_callback_t)(void);

// 初始化按键 GPIO
void button_init(void);

// 注册长按回调
void button_register_callback(button_callback_t cb);

// 启动按键检测任务
void button_start_task(void);

#endif
