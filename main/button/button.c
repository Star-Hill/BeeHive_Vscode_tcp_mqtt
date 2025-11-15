// button.c
#include "button.h"
#include "driver/gpio.h"
#include "esp_log.h"

static const char *TAG = "BUTTON";

static button_callback_t long_press_callback = NULL;

// 初始化按键 GPIO
void button_init(void)
{
    gpio_config_t io_conf = {
        .pin_bit_mask = 1ULL << BUTTON_IO,
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    gpio_config(&io_conf);

    ESP_LOGI(TAG, "按键已初始化 (IO=%d)", BUTTON_IO);
}

// 注册长按回调
void button_register_callback(button_callback_t cb)
{
    long_press_callback = cb;
}

// 按键检测任务
static void button_task(void *arg)
{
    uint32_t press_time = 0;

    while (1)
    {
        if (gpio_get_level(BUTTON_IO) == 0) // 按下（低电平）
        {
            press_time += 100;

            if (press_time >= BUTTON_LONG_PRESS_MS)
            {
                ESP_LOGI(TAG, "检测到按键长按 3 秒！");

                if (long_press_callback)
                    long_press_callback();   // 触发回调

                press_time = 0;
            }
        }
        else
        {
            press_time = 0;
        }

        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

void button_start_task(void)
{
    xTaskCreate(button_task, "button_task", 2048, NULL, 5, NULL);
}
