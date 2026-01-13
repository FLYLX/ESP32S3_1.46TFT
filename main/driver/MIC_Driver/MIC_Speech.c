/* mic_raw.c  裸驱麦克风实现 */
#include "MIC_Speech.h"


static const char *TAG = "mic_raw";
static i2s_chan_handle_t rx_chan = NULL;

/* 1. I2S 初始化 */
esp_err_t mic_raw_init(void)
{
    /* 安装 RX 通道 */
    i2s_chan_config_t chan_cfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_PORT, I2S_ROLE_MASTER);
    ESP_RETURN_ON_ERROR(i2s_new_channel(&chan_cfg, NULL, &rx_chan), TAG, "new channel failed");

    /* 标准 Philips 模式 */
    i2s_std_config_t std_cfg = {
        .clk_cfg  = I2S_STD_CLK_DEFAULT_CONFIG(SAMPLE_RATE),
        .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(MIC_BIT_WIDTH, MIC_SLOT_MODE),
        .gpio_cfg = {
            .mclk = GPIO_NUM_NC,
            .bclk = MIC_BCLK_GPIO,
            .ws   = MIC_WS_GPIO,
            .dout = GPIO_NUM_NC,
            .din  = MIC_DATA_GPIO,
            .invert_flags = {},
        },
    };
    std_cfg.slot_cfg.slot_mask = MIC_SLOT_MASK;

    ESP_RETURN_ON_ERROR(i2s_channel_init_std_mode(rx_chan, &std_cfg), TAG, "init std mode failed");
    ESP_RETURN_ON_ERROR(i2s_channel_enable(rx_chan), TAG, "enable failed");

    ESP_LOGI(TAG, "MIC ready: %d Hz, %d-bit, %s",
             SAMPLE_RATE, MIC_BIT_WIDTH, MIC_SLOT_MODE == I2S_SLOT_MODE_MONO ? "MONO" : "STEREO");
    return ESP_OK;
}

/* 2. 采样任务 */
static void mic_read_task(void *pv)
{
    const size_t bytes_per_read = 1024 * (MIC_BIT_WIDTH / 8); /* 1024 样本 */
    uint8_t *buf = malloc(bytes_per_read);
    if (!buf) {
        ESP_LOGE(TAG, "malloc failed");
        vTaskDelete(NULL);
        return;
    }

    size_t bytes_read;
    while (true) {
        ESP_ERROR_CHECK(i2s_channel_read(rx_chan, buf, bytes_per_read, &bytes_read, portMAX_DELAY));
        /* 示例：打印前 8 字节 */
        ESP_LOG_BUFFER_HEX_LEVEL(TAG, buf, 8, ESP_LOG_INFO);
        /* TODO: 写卡 / UDP / FFT … */
    }
    free(buf);
    vTaskDelete(NULL);
}

/* 3. 启动任务 */
void mic_raw_start(void)
{
    xTaskCreatePinnedToCore(mic_read_task, "mic_task", 4096, NULL, 5, NULL, 0);
}