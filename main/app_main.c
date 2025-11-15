/* MQTT (over TCP) Example

   This example code is in the Public Domain (or CC0 licensed, at your option.)

   Unless required by applicable law or agreed to in writing, this
   software is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR
   CONDITIONS OF ANY KIND, either express or implied.
*/

#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <inttypes.h>
#include "esp_system.h"
#include "nvs_flash.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "protocol_examples_common.h"

#include "esp_log.h"
#include "mqtt_client.h"


#include "esp_wifi.h"
#include "string.h"  // 用 strncpy
/*****   json文件,用来处理接收的数据   *****/
#include "cJSON.h"
/*****   外设   *****/
#include "DHT11/bsp_dht11.h"
#include "Count/count.h"
/*****   AP   *****/
#include "softap/softap.c"

#define TX_host         "Y5ZNY9HN97.iotcloud.tencentdevices.com"
#define TX_port         1883
#define TX_client_id    "Y5ZNY9HN97BeeHive"
#define TX_username     "Y5ZNY9HN97BeeHive;12010126;99c7f;1770825600"
#define TX_password     "528cadc84fe6b1a1bff5c2d12115765edc53078df0f6e11b1a4ab809d2934da8;hmacsha256"

static const char *TAG = "mqtt_example";

static void log_error_if_nonzero(const char *message, int error_code)
{
    if (error_code != 0) {
        ESP_LOGE(TAG, "Last error %s: 0x%x", message, error_code);
    }
}


/*
 * @brief Event handler registered to receive MQTT events
 *
 *  This function is called by the MQTT client event loop.
 *
 * @param handler_args user data registered to the event.
 * @param base Event base for the handler(always MQTT Base in this example).
 * @param event_id The id for the received event.
 * @param event_data The data for the event, esp_mqtt_event_handle_t.
 */
static void mqtt_event_handler(void *handler_args, esp_event_base_t base, int32_t event_id, void *event_data)
{
    ESP_LOGD(TAG, "Event dispatched from event loop base=%s, event_id=%" PRIi32 "", base, event_id);
    esp_mqtt_event_handle_t event = event_data;
    esp_mqtt_client_handle_t client = event->client;
    int msg_id;
    switch ((esp_mqtt_event_id_t)event_id) {
    case MQTT_EVENT_CONNECTED:
        ESP_LOGI(TAG, "MQTT_EVENT_CONNECTED");
        msg_id = esp_mqtt_client_publish(client, "/topic/qos1", "data_3", 0, 1, 0);
        ESP_LOGI(TAG, "sent publish successful, msg_id=%d", msg_id);

        msg_id = esp_mqtt_client_subscribe(client, "/topic/qos0", 0);
        ESP_LOGI(TAG, "sent subscribe successful, msg_id=%d", msg_id);

        msg_id = esp_mqtt_client_subscribe(client, "/topic/qos1", 1);
        ESP_LOGI(TAG, "sent subscribe successful, msg_id=%d", msg_id);

        msg_id = esp_mqtt_client_unsubscribe(client, "/topic/qos1");
        ESP_LOGI(TAG, "sent unsubscribe successful, msg_id=%d", msg_id);

        break;
    case MQTT_EVENT_DISCONNECTED:
        ESP_LOGI(TAG, "MQTT_EVENT_DISCONNECTED");
        break;

    case MQTT_EVENT_SUBSCRIBED:
        ESP_LOGI(TAG, "MQTT_EVENT_SUBSCRIBED, msg_id=%d", event->msg_id);
        msg_id = esp_mqtt_client_publish(client, "/topic/qos0", "data", 0, 0, 0);
        ESP_LOGI(TAG, "sent publish successful, msg_id=%d", msg_id);
        break;
    case MQTT_EVENT_UNSUBSCRIBED:
        ESP_LOGI(TAG, "MQTT_EVENT_UNSUBSCRIBED, msg_id=%d", event->msg_id);
        break;
    case MQTT_EVENT_PUBLISHED:
        ESP_LOGI(TAG, "MQTT_EVENT_PUBLISHED, msg_id=%d", event->msg_id);
        break;
    case MQTT_EVENT_DATA:
        ESP_LOGI(TAG, "MQTT_EVENT_DATA");
        printf("TOPIC=%.*s\r\n", event->topic_len, event->topic);
        printf("DATA=%.*s\r\n", event->data_len, event->data);
        break;
    case MQTT_EVENT_ERROR:
        ESP_LOGI(TAG, "MQTT_EVENT_ERROR");
        if (event->error_handle->error_type == MQTT_ERROR_TYPE_TCP_TRANSPORT) {
            log_error_if_nonzero("reported from esp-tls", event->error_handle->esp_tls_last_esp_err);
            log_error_if_nonzero("reported from tls stack", event->error_handle->esp_tls_stack_err);
            log_error_if_nonzero("captured as transport's socket errno",  event->error_handle->esp_transport_sock_errno);
            ESP_LOGI(TAG, "Last errno string (%s)", strerror(event->error_handle->esp_transport_sock_errno));

        }
        break;
    default:
        ESP_LOGI(TAG, "Other event id:%d", event->event_id);
        break;
    }
}

static void mqtt_app_start(void)
{
    esp_mqtt_client_config_t mqtt_cfg = {
        .broker.address.uri = CONFIG_BROKER_URL,
    };
#if CONFIG_BROKER_URL_FROM_STDIN
    char line[128];

    if (strcmp(mqtt_cfg.broker.address.uri, "FROM_STDIN") == 0) {
        int count = 0;
        printf("Please enter url of mqtt broker\n");
        while (count < 128) {
            int c = fgetc(stdin);
            if (c == '\n') {
                line[count] = '\0';
                break;
            } else if (c > 0 && c < 127) {
                line[count] = c;
                ++count;
            }
            vTaskDelay(10 / portTICK_PERIOD_MS);
        }
        mqtt_cfg.broker.address.uri = line;
        printf("Broker url: %s\n", line);
    } else {
        ESP_LOGE(TAG, "Configuration mismatch: wrong broker url");
        abort();
    }
#endif /* CONFIG_BROKER_URL_FROM_STDIN */

    esp_mqtt_client_handle_t client = esp_mqtt_client_init(&mqtt_cfg);
    /* The last argument may be used to pass data to the event handler, in this example mqtt_event_handler */
    esp_mqtt_client_register_event(client, ESP_EVENT_ANY_ID, mqtt_event_handler, NULL);
    esp_mqtt_client_start(client);
}

/*********      此处需要自定义  Start       **********/
extern float Temp;
extern float Humi;
static void user_mqtt_app_start(void)
{
    esp_mqtt_client_config_t mqtt_cfg = {
        .broker.address.hostname = TX_host,
        .broker.address.port = TX_port,
        .broker.address.transport = MQTT_TRANSPORT_OVER_TCP,
        .credentials.client_id = TX_client_id,
        .credentials.username = TX_username,
        .credentials.authentication.password = TX_password,

    };

    esp_mqtt_client_handle_t client = esp_mqtt_client_init(&mqtt_cfg);
    esp_mqtt_client_register_event(client, ESP_EVENT_ANY_ID, mqtt_event_handler, client);
    esp_mqtt_client_start(client);

    char mqtt_publish_data[1024]; // 创建足够大的缓冲区

    // 计数初始化
    gpio_init_channels();

    while (1)
    {
        DHT11(); // 温湿度
        
    // 生成 clientToken，可以用随机数或者自增计数
    static int token_id = 0;
    token_id++;

    // 格式化 JSON 为腾讯云标准上报格式
    // 格式化 JSON 为腾讯云标准上报格式，同时加入六个通道计数和总数
    snprintf(mqtt_publish_data, sizeof(mqtt_publish_data),
             "{\"method\":\"report\","
             "\"clientToken\":\"%d\","
             "\"params\":{"
             "\"temp\":%.2f,"
             "\"hum\":%.2f,"
             "\"ch1\":%lu,"
             "\"ch2\":%lu,"
             "\"ch3\":%lu,"
             "\"ch4\":%lu,"
             "\"ch5\":%lu,"
             "\"ch6\":%lu,"
             "\"total_count\":%lu"
             "}}",
             token_id,
             Temp, Humi,
             (unsigned long)channel_counts[0],
             (unsigned long)channel_counts[1],
             (unsigned long)channel_counts[2],
             (unsigned long)channel_counts[3],
             (unsigned long)channel_counts[4],
             (unsigned long)channel_counts[5],
             (unsigned long)total_count);

    // 发送消息到指定的 MQTT 主题
        const char *topic = "$thing/up/property/Y5ZNY9HN97/BeeHive";
        esp_mqtt_client_publish(client, topic, mqtt_publish_data, strlen(mqtt_publish_data), 0, 0);

    /*******    终端显示    ******/
    // 温度数据
    printf("温度 = %.2f\r\n", Temp);
    // 湿度数据
    printf("湿度 = %.2f\r\n", Humi);
    //通道计数
    for (int i = 0; i < NUM_CHANNELS; i++) {
        printf("Channel %d count: %lu\n", i, (unsigned long)channel_counts[i]);}
    //计数总数
    printf("Total count: %lu\n", total_count);
    Delay_ms(5000);
    }
}
/*********      此处需要自定义  End       **********/

/*********      这里的代码是是否选择自己配置wifi,不用menuconfig  Start       **********/
static void wifi_event_handler(void* arg, esp_event_base_t event_base,
                               int32_t event_id, void* event_data)
{
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START) {
        ESP_LOGI(TAG, "Wi-Fi STA started, connecting...");
        esp_wifi_connect();
    } else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED) {
        wifi_event_sta_disconnected_t* disconn = (wifi_event_sta_disconnected_t*) event_data;
        ESP_LOGE(TAG, "Failed to connect, reason: %d", disconn->reason);

        esp_wifi_connect(); // 自动重连
    } else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t* event = (ip_event_got_ip_t*) event_data;
        char ip_str[16]; // IPv4 最多 15 个字符 + '\0'
        esp_ip4addr_ntoa(&event->ip_info.ip, ip_str, sizeof(ip_str));
        ESP_LOGI(TAG, "Connected! Got IP: %s", ip_str);
    }
}

void wifi_init_sta(const char* ssid, const char* password)
{
    // 1. 初始化 TCP/IP 网络接口
    esp_netif_init();
    esp_netif_create_default_wifi_sta();
    // 2. 初始化 Wi-Fi
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    // 3. 注册事件回调
    ESP_ERROR_CHECK(esp_event_handler_instance_register(
        WIFI_EVENT, ESP_EVENT_ANY_ID, &wifi_event_handler, NULL, NULL));
    ESP_ERROR_CHECK(esp_event_handler_instance_register(
        IP_EVENT, IP_EVENT_STA_GOT_IP, &wifi_event_handler, NULL, NULL));
    // 4. 配置 STA 模式和参数
    wifi_config_t wifi_config = {0};
    strncpy((char*)wifi_config.sta.ssid, ssid, sizeof(wifi_config.sta.ssid)-1);
    strncpy((char*)wifi_config.sta.password, password, sizeof(wifi_config.sta.password)-1);
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
    // 5. 启动 Wi-Fi
    ESP_ERROR_CHECK(esp_wifi_start());

    ESP_LOGI(TAG, "wifi_init_sta finished. Trying to connect to SSID:%s", ssid);
}

/*********      这里的代码是是否选择自己配置wifi,不用menuconfig  End       **********/
void app_main(void)
{
    ESP_LOGI(TAG, "[APP] Startup..");
    ESP_LOGI(TAG, "[APP] Free memory: %" PRIu32 " bytes", esp_get_free_heap_size());
    ESP_LOGI(TAG, "[APP] IDF version: %s", esp_get_idf_version());

    esp_log_level_set("*", ESP_LOG_INFO);
    esp_log_level_set("mqtt_client", ESP_LOG_VERBOSE);
    esp_log_level_set("mqtt_example", ESP_LOG_VERBOSE);
    esp_log_level_set("transport_base", ESP_LOG_VERBOSE);
    esp_log_level_set("esp-tls", ESP_LOG_VERBOSE);
    esp_log_level_set("transport", ESP_LOG_VERBOSE);
    esp_log_level_set("outbox", ESP_LOG_VERBOSE);

    // ESP_ERROR_CHECK(nvs_flash_init());
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());

    //使用menuconfig的方法,官方原版在menuconfig写死的，这里不使用
    // ESP_ERROR_CHECK(example_connect());
    // mqtt_app_start();

/*************     都是自定义的             **************/
    esp_err_t ret_AP = nvs_flash_init();
    if (ret_AP == ESP_ERR_NVS_NO_FREE_PAGES || ret_AP == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        nvs_flash_erase();
        nvs_flash_init();
    }

    // 先读取 NVS 看是否存在 WiFi 数据
    char ssid[32] = {0};
    size_t len = sizeof(ssid);

    nvs_handle_t h;
    esp_err_t err_AP = nvs_open("wifi_storage", NVS_READONLY, &h);

    bool has_wifi = false;

    if (err_AP == ESP_OK)
    {
        if (nvs_get_str(h, "ssid", ssid, &len) == ESP_OK && strlen(ssid) > 0)
        {
            ESP_LOGI(TAG, "检测到 NVS 中已有 WiFi SSID: %s", ssid);
            has_wifi = true;
        }
        nvs_close(h);
    }

    // 无 WiFi → 进入 AP 配网模式
    if (!has_wifi)
    {
        ESP_LOGI(TAG, "未检测到 WiFi 配置 → 进入 AP 配网模式");
        my_wifi_softap_start();
        return;    // 配网后网页会写 NVS 并重启
    }

    // 有 WiFi 配置 → 启动按键检测任务
    button_init();
    button_register_callback(enter_config_mode);
    button_start_task();

//--------------------------------------MQTT
    // 读取存储在 NVS 中的 Wi-Fi 配置
    char stored_ssid[32] = {0};
    char stored_password[64] = {0};
    size_t ssid_len = sizeof(stored_ssid);
    size_t password_len = sizeof(stored_password);
    nvs_handle_t nvs_handle;

    esp_err_t err = nvs_open("wifi_storage", NVS_READONLY, &nvs_handle);
    if (err == ESP_OK) {
        err = nvs_get_str(nvs_handle, "ssid", stored_ssid, &ssid_len);
        if (err == ESP_OK && strlen(stored_ssid) > 0) {
            ESP_LOGI(TAG, "NVS 中读取到 SSID: %s", stored_ssid);
        }
        err = nvs_get_str(nvs_handle, "password", stored_password, &password_len);
        if (err == ESP_OK && strlen(stored_password) > 0) {
            ESP_LOGI(TAG, "NVS 中读取到密码: %s", stored_password);
        }
        nvs_close(nvs_handle);
    }

    wifi_init_sta(stored_ssid, stored_password);        //使用自定义的方法
    user_mqtt_app_start();      //启动MQTT

}
