/* mic_raw.h  裸驱麦克风接口 */
#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include "esp_err.h"
#include "driver/i2s_std.h"
#include "esp_log.h"
#include "esp_check.h"
#include "freertos/FreeRTOS.h"

/* ---------------- 用户可改宏 ---------------- */
#define I2S_PORT         I2S_NUM_1
#define SAMPLE_RATE      16000
#define MIC_BIT_WIDTH    32
#define MIC_SLOT_MODE    I2S_SLOT_MODE_MONO
#define MIC_SLOT_MASK    I2S_STD_SLOT_RIGHT   /* 根据接线选 LEFT / RIGHT */
#define MIC_BCLK_GPIO    GPIO_NUM_15
#define MIC_WS_GPIO      GPIO_NUM_2
#define MIC_DATA_GPIO    GPIO_NUM_39
/* ------------------------------------------ */
/**
 * @brief 初始化 I2S 数字麦克风（仅驱动，不含 AFE / 唤醒）
 * @return ESP_OK 成功，其它见 esp_err.h
 */
esp_err_t mic_raw_init(void);

/**
 * @brief 启动麦克风采样任务（持续读取并打印前 8 字节）
 */
void mic_raw_start(void);

#ifdef __cplusplus
}
#endif