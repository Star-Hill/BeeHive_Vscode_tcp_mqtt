#include "led.h"
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define LED_IO 19
static led_state_t current_state = LED_OFF;

void led_init(void)
{
    gpio_reset_pin(LED_IO);
    gpio_set_direction(LED_IO, GPIO_MODE_OUTPUT);
    gpio_set_level(LED_IO, 1); // 高电平灭
}

void led_set_state(led_state_t state)
{
    current_state = state;
}

static void led_task(void *arg)
{
    while (1) {
        switch (current_state) {
            case LED_OFF:
                gpio_set_level(LED_IO, 1);
                vTaskDelay(pdMS_TO_TICKS(100));
                break;
            case LED_ON:
                gpio_set_level(LED_IO, 0);
                vTaskDelay(pdMS_TO_TICKS(100));
                break;
            case LED_BLINK_SLOW:
                gpio_set_level(LED_IO, 0); // 点亮
                vTaskDelay(pdMS_TO_TICKS(1000));
                gpio_set_level(LED_IO, 1); // 熄灭
                vTaskDelay(pdMS_TO_TICKS(1000));
                break;
            case LED_BLINK_FAST:
                gpio_set_level(LED_IO, 0);
                vTaskDelay(pdMS_TO_TICKS(200));
                gpio_set_level(LED_IO, 1);
                vTaskDelay(pdMS_TO_TICKS(200));
                break;
        }
    }
}

void led_task_start(void)
{
    xTaskCreate(led_task, "led_task", 2048, NULL, 5, NULL);
}
