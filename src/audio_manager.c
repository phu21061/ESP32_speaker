#include "audio_manager.h"
#include "esp_log.h"
#include "driver/gpio.h"

#define I2S_BCK_IO              GPIO_NUM_5
#define I2S_WS_IO               GPIO_NUM_4
#define I2S_DO_IO               GPIO_NUM_6
#define AUDIO_SAMPLE_RATE       44100
#define I2S_DMA_DESC_NUM        12
#define I2S_DMA_FRAME_NUM       1024

static const char *TAG = "AUDIO_MANAGER";
i2s_chan_handle_t s_tx_handle = NULL;

void i2s_audio_init(void)
{
    ESP_LOGI(TAG, "Initializing I2S Standard Mode");

    i2s_chan_config_t chan_cfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_AUTO, I2S_ROLE_MASTER);
    chan_cfg.auto_clear = true; 
    chan_cfg.dma_desc_num = I2S_DMA_DESC_NUM;
    chan_cfg.dma_frame_num = I2S_DMA_FRAME_NUM;

    ESP_ERROR_CHECK(i2s_new_channel(&chan_cfg, &s_tx_handle, NULL));

    i2s_std_config_t std_cfg = {
        .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(AUDIO_SAMPLE_RATE),
        .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO),
        .gpio_cfg = {
            .mclk = I2S_GPIO_UNUSED,
            .bclk = I2S_BCK_IO,
            .ws   = I2S_WS_IO,
            .dout = I2S_DO_IO,
            .din  = I2S_GPIO_UNUSED,
        },
    };

    ESP_ERROR_CHECK(i2s_channel_init_std_mode(s_tx_handle, &std_cfg));
    ESP_ERROR_CHECK(i2s_channel_enable(s_tx_handle));
}
