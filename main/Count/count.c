#include "count.h"
#include "esp_timer.h"

#define NUM_CHANNELS 6
#define DEBOUNCE_US 3000  // 3ms，下降沿消抖

const gpio_num_t channels[NUM_CHANNELS] = {
    GPIO_NUM_1,
    GPIO_NUM_2,
    GPIO_NUM_3,
    GPIO_NUM_4,
    GPIO_NUM_5,
    GPIO_NUM_6
};


volatile uint32_t channel_counts[NUM_CHANNELS] = {0};
volatile uint32_t total_count = 0;

// 记录通道当前是否处于 "被遮挡" 状态
volatile bool channel_active[NUM_CHANNELS] = {false};

// 防抖时间
volatile int64_t last_trigger_time[NUM_CHANNELS] = {0};

static void IRAM_ATTR gpio_isr_handler(void* arg) {
    int ch = (int)arg;
    int level = gpio_get_level(channels[ch]);
    int64_t now = esp_timer_get_time();

    if (level == 1) {
        // 进入阻挡状态：上升沿
        channel_active[ch] = true;
    } else {
        // 离开阻挡状态：下降沿
        if (channel_active[ch] && (now - last_trigger_time[ch] > DEBOUNCE_US)) {
            channel_counts[ch]++;
            total_count++;
            last_trigger_time[ch] = now;
        }
        channel_active[ch] = false;
    }
}

void gpio_init_channels() {
    gpio_config_t io_conf = {};
    io_conf.intr_type = GPIO_INTR_ANYEDGE;  // 关键：任意边沿
    io_conf.mode = GPIO_MODE_INPUT;
    io_conf.pull_up_en = GPIO_PULLUP_ENABLE;

    gpio_install_isr_service(0);

    for (int i = 0; i < NUM_CHANNELS; i++) {
        io_conf.pin_bit_mask = (1ULL << channels[i]);
        gpio_config(&io_conf);

        gpio_isr_handler_add(channels[i], gpio_isr_handler, (void*)i);

        channel_active[i] = false;
        last_trigger_time[i] = 0;
    }
}
