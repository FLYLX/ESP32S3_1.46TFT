#ifndef _AIP33629_H_
#define _AIP33629_H_

/* 头文件 -------------------------------------------------------------------*/
#include "driver/i2c.h"
#include "esp_system.h"

/* 宏定义 -------------------------------------------------------------------*/
// AIP33629 I2C地址
#define AIP33629_I2C_ADDR 0x3C  // 7位地址，不包含读写位  0011 1100（对应8位写地址0x78）

// AIP33629 I2C总线配置
#define AIP33629_I2C_MASTER_SCL_IO 10      /*!< 触摸IC共享的SCL引脚 */
#define AIP33629_I2C_MASTER_SDA_IO 11      /*!< 触摸IC共享的SDA引脚 */
#define AIP33629_I2C_MASTER_NUM 0          /*!< I2C主机号，与触摸IC相同 */
#define AIP33629_I2C_MASTER_FREQ_HZ 400000 /*!< I2C时钟频率，与触摸IC相同 */
#define AIP33629_I2C_MASTER_TX_BUF_DISABLE 0 /*!< 禁用I2C发送缓冲区 */
#define AIP33629_I2C_MASTER_RX_BUF_DISABLE 0 /*!< 禁用I2C接收缓冲区 */

/* 函数声明 -------------------------------------------------------------------*/
#ifdef __cplusplus
extern "C" {
#endif
/**
 * @brief 初始化AIP33629驱动
 * @return esp_err_t 返回ESP_OK表示成功，否则表示失败
 */
esp_err_t AiP33629_init(void);

/**
 * @brief 向AIP33629写入命令
 * @param cmd 要写入的命令
 * @return esp_err_t 返回ESP_OK表示成功，否则表示失败
 */
esp_err_t AiP33629_Write_CMD(uint8_t cmd);

/**
 * @brief 连续写入144个字节数据
 * @param dat 要写入的数据
 * @return esp_err_t 返回ESP_OK表示成功，否则表示失败
 */
esp_err_t AiP33629_I2C_Write_144(uint8_t dat);

/**
 * @brief 固定地址写入数据
 * @param GRIDn GRID地址
 * @param SEGn SEG地址
 * @param PWMn PWM值
 * @param Lengethn 数据长度
 * @return esp_err_t 返回ESP_OK表示成功，否则表示失败
 */
esp_err_t AiP33629_I2C_Write_Single(uint8_t GRIDn, uint8_t SEGn, uint8_t PWMn, uint8_t Lengethn);

/**
 * @brief 设置RGB LED亮度
 * @param r 红色亮度 (0-255)
 * @param g 绿色亮度 (0-255)
 * @param b 蓝色亮度 (0-255)
 * @return esp_err_t 返回ESP_OK表示成功，否则表示失败
 */
esp_err_t AiP33629_LED_SCAN_RGB(uint8_t r, uint8_t g, uint8_t b);

/**
 * @brief RGB呼吸灯函数
 * @return esp_err_t 返回ESP_OK表示成功，否则表示失败
 */
esp_err_t AiP33629_LED_RGB_Breath();

/**
 * @brief RGB渐变呼吸灯函数
 * @return esp_err_t 返回ESP_OK表示成功，否则表示失败
 */
esp_err_t AiP33629_LED_RGB_Gradient_Breath();

/**
 * @brief 所有9个LED灯同步呼吸函数
 * @return esp_err_t 返回ESP_OK表示成功，否则表示失败
 */
esp_err_t AiP33629_All_LEDs_Sync_Breath();

/**
 * @brief 所有9个LED灯顺序呼吸函数
 * @return esp_err_t 返回ESP_OK表示成功，否则表示失败
 */
esp_err_t AiP33629_All_LEDs_Sequence_Breath();

/**
 * @brief 控制单个LED的RGB通道
 * @param led_num LED编号 (1-9)
 * @param r 红色亮度 (0-255)
 * @param g 绿色亮度 (0-255)
 * @param b 蓝色亮度 (0-255)
 * @return esp_err_t 返回ESP_OK表示成功，否则表示失败
 */
esp_err_t AiP33629_Control_Single_LED(uint8_t led_num, uint8_t r, uint8_t g, uint8_t b);

/**
 * @brief 设置单个LED灯亮度（修改为支持指定SEG索引）
 * @param grid_num GRID编号 (0-8 对应GRID1-GRID9)
 * @param seg_index SEG索引 (0-15 对应SEG1-SEG16)
 * @param brightness 亮度值 (0-255)
 * @return esp_err_t 返回ESP_OK表示成功，否则表示失败
 */
esp_err_t AiP33629_Set_LED_Brightness(uint8_t grid_num, uint8_t seg_index, uint8_t brightness);

/**
 * @brief 所有9个LED灯持续呼吸函数
 * @param mode 呼吸模式 (0:同步呼吸, 1:顺序呼吸)
 * @return esp_err_t 返回ESP_OK表示成功，否则表示失败
 * @note 此函数会一直运行，直到被中断
 */
esp_err_t AiP33629_All_LEDs_Continuous_Breath(uint8_t mode);

#ifdef __cplusplus
}
#endif

#endif /* _AIP33629_H_ */