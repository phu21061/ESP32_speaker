#include "tcp_server.h"
#include "audio_manager.h"
#include <string.h>
#include "esp_log.h"
#include "lwip/sockets.h"
#include "lwip/sys.h"

#define TCP_SERVER_PORT         3333
#define TCP_RX_BUFFER_SIZE      (1024 * 6)

static const char *TAG = "TCP_SERVER";

void tcp_server_task(void *pvParameters)
{
    char *rx_buffer = (char *)malloc(TCP_RX_BUFFER_SIZE);
    if (rx_buffer == NULL) {
        ESP_LOGE(TAG, "Failed to allocate memory for TCP buffer.");
        vTaskDelete(NULL);
        return;
    }

    struct sockaddr_in dest_addr = {
        .sin_addr.s_addr = htonl(INADDR_ANY),
        .sin_family = AF_INET,
        .sin_port = htons(TCP_SERVER_PORT),
    };

    int listen_sock = socket(AF_INET, SOCK_STREAM, IPPROTO_IP);
    if (listen_sock < 0) {
        ESP_LOGE(TAG, "Unable to create socket: errno %d", errno);
        free(rx_buffer);
        vTaskDelete(NULL);
        return;
    }
    
    int opt = 1;
    setsockopt(listen_sock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    if (bind(listen_sock, (struct sockaddr *)&dest_addr, sizeof(dest_addr)) != 0) {
        ESP_LOGE(TAG, "Socket bind failed: errno %d", errno);
        goto CLEANUP;
    }
    
    if (listen(listen_sock, 1) != 0) {
        ESP_LOGE(TAG, "Error occurred during listen: errno %d", errno);
        goto CLEANUP;
    }

    ESP_LOGI(TAG, "TCP Audio Server is listening on port %d", TCP_SERVER_PORT);

    while (1) {
        struct sockaddr_in source_addr;
        socklen_t addr_len = sizeof(source_addr);
        int sock = accept(listen_sock, (struct sockaddr *)&source_addr, &addr_len);
        
        if (sock < 0) {
            ESP_LOGE(TAG, "Unable to accept connection: errno %d", errno);
            continue;
        }

        ESP_LOGI(TAG, "Audio client connected.");
        
        int nodelay = 1;
        setsockopt(sock, IPPROTO_TCP, TCP_NODELAY, &nodelay, sizeof(nodelay));

        int rcvbuf_size = TCP_RX_BUFFER_SIZE;
        setsockopt(sock, SOL_SOCKET, SO_RCVBUF, &rcvbuf_size, sizeof(rcvbuf_size));

        size_t bytes_written = 0;
        while (1) {
            int len = recv(sock, rx_buffer, TCP_RX_BUFFER_SIZE, 0);
            
            if (len < 0) {
                ESP_LOGW(TAG, "TCP recv failed: errno %d", errno);
                break;
            } else if (len == 0) {
                ESP_LOGI(TAG, "Connection gracefully closed by client.");
                break;
            }

            esp_err_t err = i2s_channel_write(s_tx_handle, rx_buffer, len, &bytes_written, pdMS_TO_TICKS(1000));
            if (err != ESP_OK || bytes_written == 0) {
                ESP_LOGE(TAG, "I2S Write Timeout/Error: %s", esp_err_to_name(err));
            }
        }
        
        close(sock);
        ESP_LOGI(TAG, "TCP socket closed, awaiting new connection...");
    }

CLEANUP:
    close(listen_sock);
    free(rx_buffer);
    vTaskDelete(NULL);
}
