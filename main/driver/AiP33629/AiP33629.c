/******************************************************************************
// * 文件名：AiP33629.c
// *   作者：
// *   版本：
// *   介绍：AiP33629 通用基础函数、初始化函数，适配ESP32 I2C驱动API
******************************************************************************/

/* 头文件 -------------------------------------------------------------------*/
#include "AiP33629.h"
#include "esp_log.h"
#include "driver/i2c.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

/* 宏定义 -------------------------------------------------------------------*/
static const char *TAG = "AIP33629";

/* 变量 ---------------------------------------------------------------------*/

/* 呼吸灯波形数据 - 全局常量，供所有呼吸灯函数共享 */
const uint8_t indexWAVE[] = {
    0,  0,  1,  1,  2,  2,  2,  2,  3,  3,  4,
    4,  5,  5,  6,  7,  8,  9, 10, 11, 13,
   15, 17, 19, 22, 25, 28, 32, 36,
   41, 47, 53, 61, 69, 79, 89,102,
  116,131,149,170,193,219,255,
  255,219,193,170,149,131,116,
  102, 89, 79, 69, 61, 53, 47, 41,
   36, 32, 28, 25, 22, 19, 17, 15,
   13, 11, 10,  9,  8,  7,  6,  5,  5,  4,
    4,  3,  3,  2,  2,  2,  2,  1,  1,  0,  0
};

/* 波形数据长度 */
#define WAVE_LENGTH sizeof(indexWAVE)/sizeof(indexWAVE[0])

/* AiP33629寄存器说明 -------------------------------------------------------*/

/**
 * @brief Reg1 defination
 * Reset : 0x00
 * ------------
 * Bit7 : 0
 * Bit6 : 0
 * Bit5 : I5
 * Bit4 : I4
 * Bit3 : I3
 * Bit2 : I2
 * Bit1 : I1
 * Bit0 : I0
 * ------------
 * Inter Ris Seg current = 0.375mA * (17 + I[5:0])
 * Exter Ris Seg current = 1.12mA / Rext * (17 + I[5:0])
 */

/**
 * @brief Reg2 defination
 * Reset : 0x40
 * ------------
 * Bit7 : 0
 * Bit6 : 1
 * Bit5 : 0
 * Bit4 : 0
 * Bit3 : G_N3
 * Bit2 : G_N2
 * Bit1 : G_N1
 * Bit0 : G_N0
 * ------------
 * G_N[3:0] 
 * 0 : Grid1
 * 1 : Grid1~2
 * ...
 * 7 : Grid1~8    有效
 * 8~15 : Grid1~9 有效
 */

/**
 * @brief Reg4 defination
 * Reset : 0x50
 * ------------
 * Bit7 : 0
 * Bit6 : 1
 * Bit5 : 0
 * Bit4 : 1
 * Bit3 : DT1
 * Bit2 : DT0
 * Bit1 : TP2
 * Bit0 : TP1
 * ------------
 * DT[1:0]=00,dead zone time= 4*closck
 * DT[1:0]=01,dead zone time= 8*closck
 * DT[1:0]=10,dead zone time= 16*closck
 * DT[1:0]=11,dead zone time= 24*closck
 * ------------
 * TP2=1,过温保护2关闭
 * TP2=0,过温保护2开启（150°C左右关闭SEG输出）
 * ------------
 * TP1=1,过温保护1关闭
 * TP1=0,过温保护2开启（125°C左右SEG输出电流降低设置的1/3）
 */

/**
 * @brief Reg5 defination
 * Reset : 0x60
 * ------------
 * Bit7 : 0
 * Bit6 : 1
 * Bit5 : 1
 * Bit4 : 0
 * Bit3 : SVGD(0:if Iseg<10mA configure )(1:if Iseg≥10mA configure)
 * Bit2 : ADS(0:RAM adress start from 0x00)(1:RAM adress start from AD[7:0])
 * Bit1 : RES(0:use internal ris command)(1:use external ris command)
 * Bit0 : SLEEP (0:disable sleep command)(1:enable sleep command)
 * ------------
 */

/**
 * @brief Reg6 defination
 * Reset : 0x80
 * ------------
 * Bit7 : 1
 * Bit6 : 0
 * Bit5 : 0
 * Bit4 : 0
 * Bit3 : FR1
 * Bit2 : FR0
 * Bit1 : DON(0:display OFF)(1:display ON)
 * Bit0 : GS (0:shadow cancel OFF)(1:shadow cancel ON)
 * ------------
 * FR[1:0]=00,400Hz
 * FR[1:0]=01,800Hz
 * FR[1:0]=10,1600Hz
 * FR[1:0]=11,3200Hz
 * ------------
 */


/**
 * @brief Reg8 defination
 * Reset : 0x90
 * ------------
 * Bit7 : 1
 * Bit6 : 0
 * Bit5 : 0
 * Bit4 : 1
 * Bit3 : 0
 * Bit2 : 0
 * Bit1 : GRE (0:soft reset off)(1:soft reset on)
 * Bit0 : LVRE(0:LVR_2V off)(1:0:LVR_2V on)
 * ------------

 */


/**
 * @brief Reg10 defination
 * Reset : 0xC0
 * ------------
 * Bit7 : 1
 * Bit6 : 1
 * Bit5 : 0
 * Bit4 : 0
 * Bit3 : AD7
 * Bit2 : AD6
 * Bit1 : AD5
 * Bit0 : AD4
 * ------------
 * AD[7:4] 地址高位设定值，即GRID列选择；仅在ADS=1有效
 */


/**
 * @brief Reg11 defination
 * Reset : 0xE0
 * ------------
 * Bit7 : 1
 * Bit6 : 1
 * Bit5 : 1
 * Bit4 : 0
 * Bit3 : AD3
 * Bit2 : AD2
 * Bit1 : AD1
 * Bit0 : AD0
 * ------------
 * AD[3:0] 地址低位设定值，即GRID列选择；仅在ADS=1有效
   AD[7:0] 中设定值只在ADS=1时改变写入RAM的首地址，如果ADS=0,该寄存器写值不影响RAM首地址。
 */

/**********************************************************
//	*	函数名称：向AIP33629写入命令
//	*	功		能：发送8bit命令
//	*	参		数：cmd（发送到命令）
//	*	返 回 值：esp_err_t 返回ESP_OK表示成功，否则表示失败
***********************************************************/
esp_err_t AiP33629_Write_CMD(uint8_t cmd)				//写8位指令
{
    i2c_cmd_handle_t cmd_handle = i2c_cmd_link_create();
    if (cmd_handle == NULL) {
        ESP_LOGE(TAG, "Failed to create I2C command link");
        return ESP_FAIL;
    }

    esp_err_t ret = ESP_OK;
    
    // 发送开始信号
    ret = i2c_master_start(cmd_handle);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to send I2C start");
        i2c_cmd_link_delete(cmd_handle);
        return ret;
    }

    // 发送设备地址和写命令
    ret = i2c_master_write_byte(cmd_handle, (AIP33629_I2C_ADDR << 1) | 0, true);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to send device address");
        i2c_cmd_link_delete(cmd_handle);
        return ret;
    }

    // 发送命令字节
    ret = i2c_master_write_byte(cmd_handle, cmd, true);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to send command");
        i2c_cmd_link_delete(cmd_handle);
        return ret;
    }

    // 发送停止信号
    ret = i2c_master_stop(cmd_handle);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to send I2C stop");
        i2c_cmd_link_delete(cmd_handle);
        return ret;
    }

    // 执行I2C命令
    ret = i2c_master_cmd_begin(AIP33629_I2C_MASTER_NUM, cmd_handle, 1000 / portTICK_PERIOD_MS);
    i2c_cmd_link_delete(cmd_handle);
    
    

    return ret;
}

/**********************************************************
//	* 	函数名称：9个LED灯流水灯效果
//	* 	功		能：根据PCB上灯的实际排列顺序实现流水灯效果
//	* 	参		数：direction(方向 0:PCB正向 1:PCB反向), delay_ms(延迟时间，单位毫秒), r/g/b(颜色值 0-255)
//	* 	返 回 值：esp_err_t 返回ESP_OK表示成功，否则表示失败
//	* 	说		明：使用PCB上灯的实际排列顺序[12,5,8,11,7,10,13,6,9]
//	* 			PCB上的圆圈数字对应关系：
//	* 			PCB圆圈: 12 -> 我们的LED编号: 1
//	* 			PCB圆圈: 5 -> 我们的LED编号: 2
//	* 			PCB圆圈: 8 -> 我们的LED编号: 3
//	* 			PCB圆圈: 11 -> 我们的LED编号: 4
//	* 			PCB圆圈: 7 -> 我们的LED编号: 5
//	* 			PCB圆圈: 10 -> 我们的LED编号: 6
//	* 			PCB圆圈: 13 -> 我们的LED编号: 7
//	* 			PCB圆圈: 6 -> 我们的LED编号: 8
//	* 			PCB圆圈: 9 -> 我们的LED编号: 9
***********************************************************/
esp_err_t AiP33629_LED_Waterfall(uint8_t direction, uint16_t delay_ms, uint8_t r, uint8_t g, uint8_t b)
{
    esp_err_t ret = ESP_OK;
    
    uint8_t led_num; // 声明LED编号变量
    
    if (direction == 0) {
        // 正向流水灯 1->2->3->...->9
        for (led_num = 1; led_num <= 9; led_num++) {
            // 点亮当前灯
            ret = AiP33629_Control_Single_LED(led_num, r, g, b);
            if (ret != ESP_OK) {
                ESP_LOGE(TAG, "Failed to control LED%d", led_num);
                return ret;
            }
            
            // 延迟
            vTaskDelay(delay_ms / portTICK_PERIOD_MS);
        }
    } else {
        // 反向流水灯 9->8->7->...->1
        for (led_num = 9; led_num >= 1; led_num--) {
            // 点亮当前灯
            ret = AiP33629_Control_Single_LED(led_num, r, g, b);
            if (ret != ESP_OK) {
                ESP_LOGE(TAG, "Failed to control LED%d", led_num);
                return ret;
            }
            
            // 延迟
            vTaskDelay(delay_ms / portTICK_PERIOD_MS);
        }
    }
    
    // 最后熄灭所有灯
    for (uint8_t seg = 0; seg <= 6; seg += 3) {
        for (uint8_t grid = 0; grid < 9; grid += 3) {
            AiP33629_I2C_Write_Single(grid, seg, 0, 1);     // R通道
            AiP33629_I2C_Write_Single(grid + 1, seg, 0, 1); // G通道
            AiP33629_I2C_Write_Single(grid + 2, seg, 0, 1); // B通道
        }
    }
    
    return ESP_OK;
}

/**********************************************************
//	*	函数名称：连续地址写控制数据
//	*	功		能：连续地址写
//	*	参		数：
//	*	返 回 值：esp_err_t 返回ESP_OK表示成功，否则表示失败
***********************************************************/
esp_err_t AiP33629_I2C_Write_144(uint8_t dat)
{
    i2c_cmd_handle_t cmd_handle = i2c_cmd_link_create();
    if (cmd_handle == NULL) {
        ESP_LOGE(TAG, "Failed to create I2C command link");
        return ESP_FAIL;
    }

    esp_err_t ret = ESP_OK;
    uint8_t i;
    
    // 发送开始信号
    ret = i2c_master_start(cmd_handle);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to send I2C start");
        i2c_cmd_link_delete(cmd_handle);
        return ret;
    }

    // 发送设备地址和写命令
    ret = i2c_master_write_byte(cmd_handle, (AIP33629_I2C_ADDR << 1) | 0, true);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to send device address");
        i2c_cmd_link_delete(cmd_handle);
        return ret;
    }

    // 发送控制命令
    ret = i2c_master_write_byte(cmd_handle, 0x6C, true);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to send control command");
        i2c_cmd_link_delete(cmd_handle);
        return ret;
    }

    // 连续写入144个字节数据
    for (i = 0; i < 144; i++) {
        ret = i2c_master_write_byte(cmd_handle, dat, true);
        if (ret != ESP_OK) {
            ESP_LOGE(TAG, "Failed to send data byte %d", i);
            i2c_cmd_link_delete(cmd_handle);
            return ret;
        }
    }

    // 发送停止信号
    ret = i2c_master_stop(cmd_handle);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to send I2C stop");
        i2c_cmd_link_delete(cmd_handle);
        return ret;
    }

    // 执行I2C命令
    ret = i2c_master_cmd_begin(AIP33629_I2C_MASTER_NUM, cmd_handle, 5000 / portTICK_PERIOD_MS);
    i2c_cmd_link_delete(cmd_handle);
    
    

    return ret;
}

/**********************************************************
//	*	函数名称：固定地址写数据
//	*	功		能：固定地址写
//	*	参		数：
//	*	返 回 值：esp_err_t 返回ESP_OK表示成功，否则表示失败
***********************************************************/
esp_err_t AiP33629_I2C_Write_Single(uint8_t GRIDn, uint8_t SEGn, uint8_t PWMn, uint8_t Lengethn)
{
    // 首先设置地址
    esp_err_t ret = AiP33629_Write_CMD(0xC0 + GRIDn);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to set GRID address");
        return ret;
    }

    ret = AiP33629_Write_CMD(0xE0 + SEGn);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to set SEG address");
        return ret;
    }

    // 然后写入数据
    i2c_cmd_handle_t cmd_handle = i2c_cmd_link_create();
    if (cmd_handle == NULL) {
        ESP_LOGE(TAG, "Failed to create I2C command link");
        return ESP_FAIL;
    }

    // 发送开始信号
    ret = i2c_master_start(cmd_handle);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to send I2C start");
        i2c_cmd_link_delete(cmd_handle);
        return ret;
    }

    // 发送设备地址和写命令
    ret = i2c_master_write_byte(cmd_handle, (AIP33629_I2C_ADDR << 1) | 0, true);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to send device address");
        i2c_cmd_link_delete(cmd_handle);
        return ret;
    }

    // 发送控制命令
    ret = i2c_master_write_byte(cmd_handle, 0x6C, true);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to send control command");
        i2c_cmd_link_delete(cmd_handle);
        return ret;
    }

    // 写入指定长度的数据
    for (uint8_t i = 0; i < Lengethn; i++) {
        ret = i2c_master_write_byte(cmd_handle, PWMn, true);
        if (ret != ESP_OK) {
            ESP_LOGE(TAG, "Failed to send data byte %d", i);
            i2c_cmd_link_delete(cmd_handle);
            return ret;
        }
    }

    // 发送停止信号
    ret = i2c_master_stop(cmd_handle);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to send I2C stop");
        i2c_cmd_link_delete(cmd_handle);
        return ret;
    }

    // 执行I2C命令
    ret = i2c_master_cmd_begin(AIP33629_I2C_MASTER_NUM, cmd_handle, 5000 / portTICK_PERIOD_MS);
    i2c_cmd_link_delete(cmd_handle);
    
    

    return ret;
}

/**********************************************************
//	* 函数名称：芯片初始化
//	* 功		能：初始化内部寄存器及显示数据
//	* 参		数：
//	* 返 回 值：esp_err_t 返回ESP_OK表示成功，否则表示失败
***********************************************************/
esp_err_t AiP33629_init(void)
{
    ESP_LOGI(TAG, "Initializing AIP33629...");
    
    // I2C总线已由其他设备（如触摸IC）初始化，此处不再重复初始化
    esp_err_t ret = ESP_OK;
    
    // 寄存器初始化配置
    ret = AiP33629_Write_CMD(0x3f); // 最大电流
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to set maximum current");
        return ret;
    }

    ret = AiP33629_Write_CMD(0x48); // GRID1~GRID9均有效
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to set GRID configuration");
        return ret;
    }

    ret = AiP33629_Write_CMD(0x53); // 死区时间为四个时钟周期/无过温保护
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to set dead zone time");
        return ret;
    }

    ret = AiP33629_Write_CMD(0x6C); // 使用大于10mA电流配置/RAM从0x00开始/使用内部电阻/不睡眠
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to set RAM configuration");
        return ret;
    }

    ret = AiP33629_Write_CMD(0x87); // 使用800HZ扫描/开显示/开消影
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to set display configuration");
        return ret;
    }

    ret = AiP33629_Write_CMD(0x91); // 不使用全局复位/使能LVR功能    
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to set reset configuration");
        return ret;
    }

    ret = AiP33629_Write_CMD(0xC0); // RAM地址高位（GRID列）
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to set RAM high address");
        return ret;
    }

    ret = AiP33629_Write_CMD(0xE0); // RAM地址低位（SEG行）
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to set RAM low address");
        return ret;
    }

    ESP_LOGI(TAG, "AIP33629 initialization completed successfully");
    return ESP_OK;
}

/**********************************************************
//	*	函数名称：设置RGB LED亮度
//	*	功		能：控制RGB各通道的亮度
//	*	参		数：r(红色亮度 0-255), g(绿色亮度 0-255), b(蓝色亮度 0-255)
//	*	返 回 值：esp_err_t 返回ESP_OK表示成功，否则表示失败
***********************************************************/
esp_err_t AiP33629_LED_SCAN_RGB(uint8_t r, uint8_t g, uint8_t b)
{
    esp_err_t ret = ESP_OK;
    
    // 写入RGB数据到指定寄存器
    // 红色通道
    ret = AiP33629_I2C_Write_Single(0x03, 0x00, r, 1);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to set red LED");
        return ret;
    }
    
    // 绿色通道
    ret = AiP33629_I2C_Write_Single(0x04, 0x00, g, 1);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to set green LED");
        return ret;
    }
    
    // 蓝色通道
    ret = AiP33629_I2C_Write_Single(0x05, 0x00, b, 1);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to set blue LED");
        return ret;
    }
    
    return ret;
}

/**********************************************************
//	*	函数名称：RGB呼吸灯函数
//	*	功		能：实现RGB各通道的呼吸灯效果
//	*	参		数：无
//	*	返 回 值：esp_err_t 返回ESP_OK表示成功，否则表示失败
***********************************************************/
esp_err_t AiP33629_LED_RGB_Breath()
{
    unsigned int i;
    
    // 红色呼吸
    for(i = 0; i < WAVE_LENGTH; i++) {
        esp_err_t ret = AiP33629_LED_SCAN_RGB(indexWAVE[i], 0x00, 0x00);
        if (ret != ESP_OK) {
            ESP_LOGE(TAG, "Failed to set red breath");
            return ret;
        }
        vTaskDelay(20 / portTICK_PERIOD_MS);
    }
    
    // 绿色呼吸
    for(i = 0; i < WAVE_LENGTH; i++) {
        esp_err_t ret = AiP33629_LED_SCAN_RGB(0x00, indexWAVE[i], 0x00);
        if (ret != ESP_OK) {
            ESP_LOGE(TAG, "Failed to set green breath");
            return ret;
        }
        vTaskDelay(20 / portTICK_PERIOD_MS);
    }
    
    // 蓝色呼吸
    for(i = 0; i < WAVE_LENGTH; i++) {
        esp_err_t ret = AiP33629_LED_SCAN_RGB(0x00, 0x00, indexWAVE[i]);
        if (ret != ESP_OK) {
            ESP_LOGE(TAG, "Failed to set blue breath");
            return ret;
        }
        vTaskDelay(20 / portTICK_PERIOD_MS);
    }
    
    // 紫色呼吸
    for(i = 0; i < WAVE_LENGTH; i++) {
        esp_err_t ret = AiP33629_LED_SCAN_RGB(indexWAVE[i], 0x00, indexWAVE[i]);
        if (ret != ESP_OK) {
            ESP_LOGE(TAG, "Failed to set purple breath");
            return ret;
        }
        vTaskDelay(20 / portTICK_PERIOD_MS);
    }
    
    // 黄色呼吸
    for(i = 0; i < WAVE_LENGTH; i++) {
        esp_err_t ret = AiP33629_LED_SCAN_RGB(indexWAVE[i], indexWAVE[i], 0x00);
        if (ret != ESP_OK) {
            ESP_LOGE(TAG, "Failed to set yellow breath");
            return ret;
        }
        vTaskDelay(20 / portTICK_PERIOD_MS);
    }
    
    // 青色呼吸
    for(i = 0; i < WAVE_LENGTH; i++) {
        esp_err_t ret = AiP33629_LED_SCAN_RGB(0x00, indexWAVE[i], indexWAVE[i]);
        if (ret != ESP_OK) {
            ESP_LOGE(TAG, "Failed to set cyan breath");
            return ret;
        }
        vTaskDelay(20 / portTICK_PERIOD_MS);
    }
    
    // 白色呼吸
    for(i = 0; i < WAVE_LENGTH; i++) {
        esp_err_t ret = AiP33629_LED_SCAN_RGB(indexWAVE[i], indexWAVE[i], indexWAVE[i]);
        if (ret != ESP_OK) {
            ESP_LOGE(TAG, "Failed to set white breath");
            return ret;
        }
        vTaskDelay(20 / portTICK_PERIOD_MS);
    }
    
    return ESP_OK;
}

/**********************************************************
//	* 	函数名称：RGB渐变呼吸灯函数
//	* 	功		能：实现RGB颜色渐变的呼吸灯效果
//	* 	参		数：无
//	* 	返 回 值：esp_err_t 返回ESP_OK表示成功，否则表示失败
***********************************************************/
esp_err_t AiP33629_LED_RGB_Gradient_Breath()
{
    unsigned char i;
    
    // 红-黄渐变
    for(i = 0; i < 255; i++) {
        esp_err_t ret = AiP33629_LED_SCAN_RGB(254, i, 0);
        if (ret != ESP_OK) {
            ESP_LOGE(TAG, "Failed to set red-yellow gradient");
            return ret;
        }
        vTaskDelay(5 / portTICK_PERIOD_MS);
    }
    
    // 黄-绿渐变
    for(i = 0; i < 255; i++) {
        esp_err_t ret = AiP33629_LED_SCAN_RGB(254-i, 254, 0);
        if (ret != ESP_OK) {
            ESP_LOGE(TAG, "Failed to set yellow-green gradient");
            return ret;
        }
        vTaskDelay(5 / portTICK_PERIOD_MS);
    }
    
    // 绿-青渐变
    for(i = 0; i < 255; i++) {
        esp_err_t ret = AiP33629_LED_SCAN_RGB(0, 254, i);
        if (ret != ESP_OK) {
            ESP_LOGE(TAG, "Failed to set green-cyan gradient");
            return ret;
        }
        vTaskDelay(5 / portTICK_PERIOD_MS);
    }
    
    // 青-蓝渐变
    for(i = 0; i < 255; i++) {
        esp_err_t ret = AiP33629_LED_SCAN_RGB(0, 254-i, 254);
        if (ret != ESP_OK) {
            ESP_LOGE(TAG, "Failed to set cyan-blue gradient");
            return ret;
        }
        vTaskDelay(5 / portTICK_PERIOD_MS);
    }
    
    // 蓝-紫渐变
    for(i = 0; i < 255; i++) {
        esp_err_t ret = AiP33629_LED_SCAN_RGB(i, 0, 254);
        if (ret != ESP_OK) {
            ESP_LOGE(TAG, "Failed to set blue-purple gradient");
            return ret;
        }
        vTaskDelay(5 / portTICK_PERIOD_MS);
    }
    
    // 紫-红渐变
    for(i = 0; i < 255; i++) {
        esp_err_t ret = AiP33629_LED_SCAN_RGB(254, 0, 254-i);
        if (ret != ESP_OK) {
            ESP_LOGE(TAG, "Failed to set purple-red gradient");
            return ret;
        }
        vTaskDelay(5 / portTICK_PERIOD_MS);
    }
    
    return ESP_OK;
}

/**********************************************************
//	* 	函数名称：控制单个RGB灯
//	* 	功		能：独立控制单个RGB灯的开关和颜色
//	* 	参		数：led_num(LED灯编号 1-9), r(红色亮度 0-255), g(绿色亮度 0-255), b(蓝色亮度 0-255)
//	* 	返 回 值：esp_err_t 返回ESP_OK表示成功，否则表示失败
//	* 	注		释：
//	* 			硬件控制逻辑：
//	* 			- SEG1/4/7分别控制三组灯(每组3个灯)的输入电流
//	* 			- SEG索引为0, 3, 6对应物理SEG1, SEG4, SEG7
//	* 			- GRID1-9控制RGB输出端，每个灯使用3个连续GRID控制RGB
//	* 			- 灯1: SEG1(0) + GRID1-3(0-2); 灯2: SEG1(0) + GRID4-6(3-5); 灯3: SEG1(0) + GRID7-9(6-8)
//	* 			- 灯4: SEG4(3) + GRID1-3(0-2); 灯5: SEG4(3) + GRID4-6(3-5); 灯6: SEG4(3) + GRID7-9(6-8)
//	* 			- 灯7: SEG7(6) + GRID1-3(0-2); 灯8: SEG7(6) + GRID4-6(3-5); 灯9: SEG7(6) + GRID7-9(6-8)
//	* 			- AiP33629_I2C_Write_Single中GRIDn参数为0-8，对应GRID1-GRID9
//	* 			- AiP33629_I2C_Write_Single中SEGn参数为0-15，对应SEG1-SEG16
***********************************************************/
esp_err_t AiP33629_Control_Single_LED(uint8_t led_num, uint8_t r, uint8_t g, uint8_t b)
{
    if (led_num < 1 || led_num > 9) {
        ESP_LOGE(TAG, "Invalid led_num: %d, must be 1-9", led_num);
        return ESP_ERR_INVALID_ARG;
    }
    
    esp_err_t ret = ESP_OK;
    
    // 计算SEG和GRID编号
    uint8_t seg_index;   // 0-15，对应SEG1-SEG16的索引
    uint8_t grid_start;  // 0-8，对应GRID1-GRID9
    
    // 根据灯编号确定SEG和GRID
    if (led_num <= 3) {
        seg_index = 0;        // SEG1的索引是0
        grid_start = (led_num - 1) * 3;  // GRID1-3对应0-2，GRID4-6对应3-5，GRID7-9对应6-8
    } else if (led_num <= 6) {
        seg_index = 3;        // SEG4的索引是3
        grid_start = (led_num - 4) * 3;  // GRID1-3对应0-2，GRID4-6对应3-5，GRID7-9对应6-8
    } else {
        seg_index = 6;        // SEG7的索引是6
        grid_start = (led_num - 7) * 3;  // GRID1-3对应0-2，GRID4-6对应3-5，GRID7-9对应6-8
    }
    
    // 确保GRID编号在有效范围内(0-8)
    if (grid_start + 2 > 8) {
        ESP_LOGE(TAG, "Invalid GRID range for LED%d: GRID%d-GRID%d (0-8 index)", led_num, grid_start, grid_start + 2);
        return ESP_ERR_INVALID_ARG;
    }
    
    // 控制LED的RGB通道
    
    // 直接设置当前灯的RGB通道，不需要先关闭所有灯
    // 红色通道 (GRID1/4/7)
    ret = AiP33629_I2C_Write_Single(grid_start, seg_index, r, 1);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to set red channel for LED%d", led_num);
        return ret;
    }
    
    // 绿色通道 (GRID2/5/8)
    ret = AiP33629_I2C_Write_Single(grid_start + 1, seg_index, g, 1);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to set green channel for LED%d", led_num);
        return ret;
    }
    
    // 蓝色通道 (GRID3/6/9)
    ret = AiP33629_I2C_Write_Single(grid_start + 2, seg_index, b, 1);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to set blue channel for LED%d", led_num);
        return ret;
    }
    
    return ret;
}

/**********************************************************
//	* 	函数名称：设置单个LED灯亮度
//	* 	功		能：控制单个LED灯的亮度
//	* 	参		数：grid_num(GRID编号 0-8对应GRID1-GRID9), seg_index(SEG索引 0-15), brightness(亮度 0-255)
//	* 	返 回 值：esp_err_t 返回ESP_OK表示成功，否则表示失败
//	* 	说		明：修改为只设置指定GRID和SEG的亮度，避免影响其他灯
***********************************************************/
esp_err_t AiP33629_Set_LED_Brightness(uint8_t grid_num, uint8_t seg_index, uint8_t brightness)
{
    if (grid_num > 8) {
        ESP_LOGE(TAG, "Invalid grid_num: %d, must be 0-8", grid_num);
        return ESP_ERR_INVALID_ARG;
    }
    
    if (seg_index > 15) {
        ESP_LOGE(TAG, "Invalid seg_index: %d, must be 0-15", seg_index);
        return ESP_ERR_INVALID_ARG;
    }
    
    // 只设置指定GRID和SEG的亮度，避免影响其他灯
    return AiP33629_I2C_Write_Single(grid_num, seg_index, brightness, 1);
}

/**********************************************************
//	* 	函数名称：所有9个LED灯同步呼吸函数
//	* 	功		能：实现所有9个LED灯同步呼吸的效果
//	* 	参		数：无
//	* 	返 回 值：esp_err_t 返回ESP_OK表示成功，否则表示失败
***********************************************************/
esp_err_t AiP33629_All_LEDs_Sync_Breath()
{
    unsigned int i;
    
    // 所有灯同步呼吸
    for(i = 0; i < WAVE_LENGTH; i++) {
        for (uint8_t grid = 0; grid < 9; grid++) {
            uint8_t seg_index;
            // 根据GRID号码确定对应的SEG索引
            if (grid < 3) seg_index = 0;      // GRID0-2 -> SEG0 (LED1-3)
            else if (grid < 6) seg_index = 3; // GRID3-5 -> SEG3 (LED4-6)
            else seg_index = 6;               // GRID6-8 -> SEG6 (LED7-9)
            
            esp_err_t ret = AiP33629_Set_LED_Brightness(grid, seg_index, indexWAVE[i]);
            if (ret != ESP_OK) {
                ESP_LOGE(TAG, "Failed to set brightness for GRID%d", grid + 1);
                return ret;
            }
        }
        vTaskDelay(20 / portTICK_PERIOD_MS);
    }
    
    return ESP_OK;
}

/**********************************************************
//	* 	函数名称：所有9个LED灯顺序呼吸函数
//	* 	功		能：实现所有9个LED灯按顺序依次呼吸的效果
//	* 	参		数：无
//	* 	返 回 值：esp_err_t 返回ESP_OK表示成功，否则表示失败
***********************************************************/
esp_err_t AiP33629_All_LEDs_Sequence_Breath()
{
    unsigned int i;
    
    // 所有灯顺序呼吸，每个灯依次完成一个呼吸周期
    for (uint8_t grid = 0; grid < 9; grid++) {
        ESP_LOGI(TAG, "GRID%d breathing...", grid + 1);
        
        for(i = 0; i < WAVE_LENGTH; i++) {
            uint8_t seg_index;
            // 根据GRID号码确定对应的SEG索引
            if (grid < 3) seg_index = 0;      // GRID0-2 -> SEG0 (LED1-3)
            else if (grid < 6) seg_index = 3; // GRID3-5 -> SEG3 (LED4-6)
            else seg_index = 6;               // GRID6-8 -> SEG6 (LED7-9)
            
            esp_err_t ret = AiP33629_Set_LED_Brightness(grid, seg_index, indexWAVE[i]);
            if (ret != ESP_OK) {
                ESP_LOGE(TAG, "Failed to set brightness for GRID%d", grid + 1);
                return ret;
            }
            vTaskDelay(20 / portTICK_PERIOD_MS);
        }
    }
    
    return ESP_OK;
}

/**********************************************************
//	* 	函数名称：所有9个LED灯持续呼吸函数
//	* 	功		能：实现所有9个LED灯持续呼吸的效果
//	* 	参		数：mode(呼吸模式 0:同步呼吸, 1:顺序呼吸)
//	* 	返 回 值：esp_err_t 返回ESP_OK表示成功，否则表示失败
//	* 	注		意：此函数会一直运行，直到被中断
***********************************************************/
esp_err_t AiP33629_All_LEDs_Continuous_Breath(uint8_t mode)
{
    unsigned int i;
    
    ESP_LOGI(TAG, "Starting continuous breath mode %d...", mode);
    
    // 无限循环，一直呼吸
    while (1) {
        if (mode == 0) {
            // 模式0：所有灯同步呼吸
            for(i = 0; i < WAVE_LENGTH; i++) {
                // 一次性设置所有9个灯的亮度
                for (uint8_t grid = 0; grid < 9; grid++) {
                    uint8_t seg_index;
                    // 根据GRID号码确定对应的SEG索引
                    if (grid < 3) seg_index = 0;      // GRID0-2 -> SEG0 (LED1-3)
                    else if (grid < 6) seg_index = 3; // GRID3-5 -> SEG3 (LED4-6)
                    else seg_index = 6;               // GRID6-8 -> SEG6 (LED7-9)
                    
                    esp_err_t ret = AiP33629_Set_LED_Brightness(grid, seg_index, indexWAVE[i]);
                    if (ret != ESP_OK) {
                        ESP_LOGE(TAG, "Failed to set brightness for GRID%d", grid + 1);
                        return ret;
                    }
                }
                vTaskDelay(20 / portTICK_PERIOD_MS);
            }
        } else {
            // 模式1：所有灯顺序呼吸
            for (uint8_t grid = 0; grid < 9; grid++) {
                ESP_LOGI(TAG, "GRID%d breathing...", grid + 1);
                
                for(i = 0; i < WAVE_LENGTH; i++) {
                    uint8_t seg_index;
                    // 根据GRID号码确定对应的SEG索引
                    if (grid < 3) seg_index = 0;      // GRID0-2 -> SEG0 (LED1-3)
                    else if (grid < 6) seg_index = 3; // GRID3-5 -> SEG3 (LED4-6)
                    else seg_index = 6;               // GRID6-8 -> SEG6 (LED7-9)
                    
                    esp_err_t ret = AiP33629_Set_LED_Brightness(grid, seg_index, indexWAVE[i]);
                    if (ret != ESP_OK) {
                        ESP_LOGE(TAG, "Failed to set brightness for GRID%d", grid + 1);
                        return ret;
                    }
                    vTaskDelay(20 / portTICK_PERIOD_MS);
                }
            }
        }
    }
    
    // 理论上不会到达这里
    return ESP_OK;
}