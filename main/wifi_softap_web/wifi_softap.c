#include "wifi_softap.h"

#include <string.h>
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_http_server.h"
#include "nvs_flash.h"
#include "nvs.h"

#include "led.h"

static const char *TAG = "SoftAP";

// softAP 参数
#define EXAMPLE_ESP_WIFI_SSID      "ESP32_CONNECT"
#define EXAMPLE_ESP_WIFI_PASS      "12344321"
#define EXAMPLE_ESP_WIFI_CHANNEL   6
#define EXAMPLE_MAX_STA_CONN       4

// 保存从网页提交的配置
char received_ssid[32] = {0};
char received_pass[64] = {0};

// HTML 页面（适配手机，居中美化）
static const char *html_form =
"<!DOCTYPE html>"
"<html lang=\"zh-CN\">"
"<head>"
"<meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0\">"
"<style>"
"body {"
"  display: flex;"
"  justify-content: center;"
"  align-items: center;"
"  height: 100vh;"
"  margin: 0;"
"  font-family: Arial, sans-serif;"
"  background-color: #f0f2f5;"
"}"
".container {"
"  background: #fff;"
"  padding: 20px 30px;"
"  border-radius: 12px;"
"  box-shadow: 0 4px 10px rgba(0,0,0,0.1);"
"  width: 90%;"
"  max-width: 400px;"
"  text-align: center;"
"}"
"h2 {"
"  margin-bottom: 20px;"
"  color: #333;"
"}"
"input[type=text], input[type=password] {"
"  width: 100%;"
"  padding: 12px 10px;"
"  margin: 8px 0;"
"  border: 1px solid #ccc;"
"  border-radius: 8px;"
"  box-sizing: border-box;"
"  font-size: 16px;"
"}"
"input[type=submit] {"
"  background-color: #4CAF50;"
"  color: white;"
"  padding: 12px 20px;"
"  border: none;"
"  border-radius: 8px;"
"  cursor: pointer;"
"  font-size: 16px;"
"}"
"input[type=submit]:hover {"
"  background-color: #45a049;"
"}"
"</style>"
"</head>"
"<body>"
"<div class=\"container\">"
"<h2>ESP32 WiFi 配网</h2>"
"<form action=\"/wifi\" method=\"post\">"
"WiFi 名称:<br><input type=\"text\" name=\"ssid\" placeholder=\"输入 WiFi 名称\"><br>"
"WiFi 密码:<br><input type=\"password\" name=\"password\" placeholder=\"输入 WiFi 密码\"><br><br>"
"<input type=\"submit\" value=\"提交\">"
"</form>"
"</div>"
"</body>"
"</html>";

// ====================== HTTP Handlers ==========================

// GET /  显示表单网页
static esp_err_t root_get_handler(httpd_req_t *req)
{
    httpd_resp_set_type(req, "text/html");
    httpd_resp_send(req, html_form, strlen(html_form));
    return ESP_OK;
}

static const httpd_uri_t root = {
    .uri       = "/",
    .method    = HTTP_GET,
    .handler   = root_get_handler,
};

// POST /wifi   接收 SSID 和密码
static esp_err_t wifi_post_handler(httpd_req_t *req)
{
    char buf[128];
    int len = httpd_req_recv(req, buf, sizeof(buf) - 1);

    if (len <= 0) {
        return ESP_FAIL;
    }
    buf[len] = 0;

    // 解析格式：ssid=XXXX&password=YYYY
    sscanf(buf, "ssid=%31[^&]&password=%63s", received_ssid, received_pass);

    ESP_LOGI(TAG, "收到 SSID: %s", received_ssid);
    ESP_LOGI(TAG, "收到 PASS: %s", received_pass);

    // --- 打开 NVS ---
    nvs_handle_t nvs_handle;
    esp_err_t err = nvs_open("wifi_storage", NVS_READWRITE, &nvs_handle);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "NVS 打开失败: %s", esp_err_to_name(err));
        return ESP_FAIL;
    }

    // --- 尝试读取已有的 WiFi 信息 ---
    char stored_ssid[32] = {0};
    char stored_pass[64] = {0};
    size_t ssid_len = sizeof(stored_ssid);
    size_t pass_len  = sizeof(stored_pass);

    bool nvs_has_wifi = true;

    err = nvs_get_str(nvs_handle, "ssid", stored_ssid, &ssid_len);
    if (err == ESP_ERR_NVS_NOT_FOUND) {
        ESP_LOGW(TAG, "首次使用，NVS 中没有 SSID");
        nvs_has_wifi = false;
    } else if (err != ESP_OK) {
        ESP_LOGE(TAG, "读取 NVS SSID 失败: %s", esp_err_to_name(err));
        nvs_close(nvs_handle);
        return ESP_FAIL;
    }

    if (nvs_has_wifi) {
        err = nvs_get_str(nvs_handle, "password", stored_pass, &pass_len);
        if (err != ESP_OK) {
            ESP_LOGE(TAG, "读取 NVS 密码失败: %s", esp_err_to_name(err));
            nvs_close(nvs_handle);
            return ESP_FAIL;
        }

        ESP_LOGI(TAG, "NVS 中存储的 SSID: %s", stored_ssid);
        ESP_LOGI(TAG, "NVS 中存储的 PASS: %s", stored_pass);

        // 如果数据完全一致，则不覆盖
        if (strcmp(received_ssid, stored_ssid) == 0 &&
            strcmp(received_pass, stored_pass) == 0)
        {
            ESP_LOGI(TAG, "新数据与 NVS 相同，不覆盖");
            httpd_resp_sendstr(req, "WiFi 配置已存在，无需更新");
            nvs_close(nvs_handle);
            return ESP_OK;
        }
    }

    // =========== 写入新的 WiFi 信息 ===========
    ESP_LOGI(TAG, "写入新的 WiFi 信息到 NVS");

    err = nvs_set_str(nvs_handle, "ssid", received_ssid);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "保存 SSID 失败: %s", esp_err_to_name(err));
        nvs_close(nvs_handle);
        return ESP_FAIL;
    }

    err = nvs_set_str(nvs_handle, "password", received_pass);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "保存密码失败: %s", esp_err_to_name(err));
        nvs_close(nvs_handle);
        return ESP_FAIL;
    }

    err = nvs_commit(nvs_handle);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "NVS commit 失败: %s", esp_err_to_name(err));
        nvs_close(nvs_handle);
        return ESP_FAIL;
    }

    ESP_LOGI(TAG, "WiFi 信息已成功写入 NVS");
    led_set_state(LED_ON);

    nvs_close(nvs_handle);

    // 回复客户端
    httpd_resp_sendstr(req, "WiFi 已保存！设备将重启连接...");

    // 软件复位
    vTaskDelay(pdMS_TO_TICKS(500));
    esp_restart();
    return ESP_OK;
}


static const httpd_uri_t wifi_post = {
    .uri       = "/wifi",
    .method    = HTTP_POST,
    .handler   = wifi_post_handler,
};

// ====================== HTTP Server 启动 ==========================

static void start_web_server()
{
    httpd_handle_t server = NULL;
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.server_port = 80;

    if (httpd_start(&server, &config) == ESP_OK) {
        httpd_register_uri_handler(server, &root);
        httpd_register_uri_handler(server, &wifi_post);
        ESP_LOGI(TAG, "Web server 启动完成");
    }
}

// ====================== SoftAP ==========================

static void wifi_event_handler(void* arg, esp_event_base_t event_base,
                               int32_t event_id, void* event_data)
{
    if (event_id == WIFI_EVENT_AP_STACONNECTED) {
        wifi_event_ap_staconnected_t* event = (wifi_event_ap_staconnected_t*) event_data;
        ESP_LOGI(TAG, "STA CONNECTED");
    } 
    else if (event_id == WIFI_EVENT_AP_STADISCONNECTED) {
        wifi_event_ap_stadisconnected_t* event = (wifi_event_ap_stadisconnected_t*) event_data;
        ESP_LOGI(TAG, "STA DISCONNECTED");
    }
}

void my_wifi_softap_start()
{
    // 初始化 LED
    led_init();
    led_task_start();
    led_set_state(LED_BLINK_SLOW); // 等待配网，慢闪

    ESP_ERROR_CHECK(esp_netif_init());
    // ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_ap();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    ESP_ERROR_CHECK(esp_event_handler_instance_register(
        WIFI_EVENT,
        ESP_EVENT_ANY_ID,
        &wifi_event_handler,
        NULL,
        NULL));

    wifi_config_t wifi_config = {
        .ap = {
            .ssid = EXAMPLE_ESP_WIFI_SSID,
            .ssid_len = strlen(EXAMPLE_ESP_WIFI_SSID),
            .channel = EXAMPLE_ESP_WIFI_CHANNEL,
            .password = EXAMPLE_ESP_WIFI_PASS,
            .max_connection = EXAMPLE_MAX_STA_CONN,
            .authmode = WIFI_AUTH_WPA2_PSK,
        },
    };

    if (strlen(EXAMPLE_ESP_WIFI_PASS) == 0) {
        wifi_config.ap.authmode = WIFI_AUTH_OPEN;
    }

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_AP));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_AP, &wifi_config));
    ESP_ERROR_CHECK(esp_wifi_start());

    ESP_LOGI(TAG, "SoftAP 启动完成 SSID:%s  PASS:%s",
             EXAMPLE_ESP_WIFI_SSID, EXAMPLE_ESP_WIFI_PASS);

    // 启动 HTTP
    start_web_server();
}


