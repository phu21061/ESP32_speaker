/**
 * @file main.c
 * @brief ESP32 Smart Speaker Application (Modularized)
 *
 * This application provides a smart speaker functionality using an ESP32.
 * It connects to Wi-Fi via SmartConfig, listens for incoming audio streams
 * on a TCP port, and outputs the audio via I2S to a DAC/Amplifier.
 *
 * @author [Your Name]
 * @date [Current Date]
 */

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs_flash.h"
#include "esp_log.h"

#include "wifi_manager.h"
#include "audio_manager.h"
#include "tcp_server.h"

static const char *TAG = "SMART_SPEAKER";

/**
 * @brief Application Entry Point
 */
void app_main(void) 
{
    ESP_LOGI(TAG, "Initializing Smart Speaker System...");

    /* 1. Initialize NVS (Required for Wi-Fi and SmartConfig) */
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ESP_ERROR_CHECK(nvs_flash_init());
    }

    /* 2. Hardware and Peripherals Setup */
    hardware_init();
    i2s_audio_init();

    /* 3. Networking Setup */
    wifi_init_sta();

    ESP_LOGI(TAG, "Waiting for network connectivity before starting server...");
    
    /* Wait indefinitely until Wi-Fi connects successfully for the first time */
    xEventGroupWaitBits(s_wifi_event_group, WIFI_CONNECTED_BIT, false, true, portMAX_DELAY);

    ESP_LOGI(TAG, "Network ready. Booting TCP Audio Server...");
    
    /* 4. Start Application Tasks */
    xTaskCreate(tcp_server_task, "tcp_server", 8192, NULL, 5, NULL);
    
    /* app_main can now exit; tasks will handle the core logic */
}
