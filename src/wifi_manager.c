#include "wifi_manager.h"
#include <string.h>
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_smartconfig.h"
#include "driver/gpio.h"
#include "freertos/task.h"

#define WIFI_RETRY_MAXIMUM      5
#define LED_WIFI_STATUS_PIN     GPIO_NUM_10

static const char *TAG = "WIFI_MANAGER";
EventGroupHandle_t s_wifi_event_group;
static volatile bool s_is_smartconfig_running = false;
static uint8_t s_wifi_retry_count = 0;

void hardware_init(void)
{
    gpio_reset_pin(LED_WIFI_STATUS_PIN);
    gpio_set_direction(LED_WIFI_STATUS_PIN, GPIO_MODE_OUTPUT);
    gpio_set_level(LED_WIFI_STATUS_PIN, 0);
}

static void smartconfig_task(void *parm)
{
    ESP_LOGI(TAG, "SmartConfig started. Awaiting configuration via ESPTouch App...");
    ESP_ERROR_CHECK(esp_smartconfig_set_type(SC_TYPE_ESPTOUCH));
    
    smartconfig_start_config_t cfg = SMARTCONFIG_START_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_smartconfig_start(&cfg));
    
    while (1) {
        EventBits_t uxBits = xEventGroupWaitBits(s_wifi_event_group, WIFI_CONNECTED_BIT | SMARTCONFIG_DONE_BIT, true, false, portMAX_DELAY);
        
        if (uxBits & WIFI_CONNECTED_BIT) {
            ESP_LOGI(TAG, "Wi-Fi connected. Stopping SmartConfig.");
            esp_smartconfig_stop();
            s_is_smartconfig_running = false;
            vTaskDelete(NULL);
        }
        
        if (uxBits & SMARTCONFIG_DONE_BIT) {
            ESP_LOGI(TAG, "SmartConfig configuration applied successfully.");
            esp_smartconfig_stop();
            s_is_smartconfig_running = false;
            vTaskDelete(NULL);
        }
    }
}

static void wifi_event_handler(void *arg, esp_event_base_t event_base, int32_t event_id, void *event_data)
{
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START) {
        ESP_LOGI(TAG, "Wi-Fi started, attempting to connect to saved AP...");
        esp_wifi_connect();
    }
    else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED) {
        xEventGroupClearBits(s_wifi_event_group, WIFI_CONNECTED_BIT);
        gpio_set_level(LED_WIFI_STATUS_PIN, 0);
        
        if (s_wifi_retry_count < WIFI_RETRY_MAXIMUM) {
            ESP_LOGW(TAG, "Wi-Fi disconnected. Retrying connection (%d/%d)...", s_wifi_retry_count + 1, WIFI_RETRY_MAXIMUM);
            esp_wifi_connect();
            s_wifi_retry_count++;
        } else {
            ESP_LOGW(TAG, "Failed to connect to Wi-Fi. Launching SmartConfig...");
            if (!s_is_smartconfig_running) {
                s_is_smartconfig_running = true;
                xTaskCreate(smartconfig_task, "smartconfig_task", 4096, NULL, 3, NULL);
            }
        }
    }
    else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t *event = (ip_event_got_ip_t *)event_data;
        ESP_LOGI(TAG, "Network Connected! Assigned IP: " IPSTR, IP2STR(&event->ip_info.ip));
        
        s_wifi_retry_count = 0; /* Reset retry count on successful connection */
        xEventGroupSetBits(s_wifi_event_group, WIFI_CONNECTED_BIT);
        gpio_set_level(LED_WIFI_STATUS_PIN, 1);
    }
    else if (event_base == SC_EVENT && event_id == SC_EVENT_GOT_SSID_PSWD) {
        ESP_LOGI(TAG, "SmartConfig received credentials");
        smartconfig_event_got_ssid_pswd_t *evt = (smartconfig_event_got_ssid_pswd_t *)event_data;
        wifi_config_t wifi_config = {0};
        
        memcpy(wifi_config.sta.ssid, evt->ssid, sizeof(wifi_config.sta.ssid));
        memcpy(wifi_config.sta.password, evt->password, sizeof(wifi_config.sta.password));
        wifi_config.sta.bssid_set = evt->bssid_set;
        if (evt->bssid_set) {
            memcpy(wifi_config.sta.bssid, evt->bssid, sizeof(wifi_config.sta.bssid));
        }
        
        ESP_LOGI(TAG, "Target SSID: %s", (char *)evt->ssid);
        
        ESP_ERROR_CHECK(esp_wifi_disconnect());
        ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
        esp_wifi_connect();
    }
    else if (event_base == SC_EVENT && event_id == SC_EVENT_SEND_ACK_DONE) {
        xEventGroupSetBits(s_wifi_event_group, SMARTCONFIG_DONE_BIT);
    }
}

void wifi_init_sta(void)
{
    s_wifi_event_group = xEventGroupCreate();
    
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, &wifi_event_handler, NULL));
    ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, &wifi_event_handler, NULL));
    ESP_ERROR_CHECK(esp_event_handler_register(SC_EVENT, ESP_EVENT_ANY_ID, &wifi_event_handler, NULL));

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_start());
    esp_wifi_set_ps(WIFI_PS_NONE); 
}
