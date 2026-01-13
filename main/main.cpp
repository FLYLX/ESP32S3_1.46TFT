/*
 * SPDX-FileCopyrightText: 2025 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: CC0-1.0
 */

#include "esp_check.h"
#include "esp_display_panel.hpp"
#include "esp_lib_utils.h"
#include "esp_heap_caps.h"  // 添加内存监控所需的头文件
#include "lvgl.h"
#include "lvgl_v8_port.h"
#include "lv_demos.h"
#include "bidi_switch_knob.h"
#include "knob.h"
#include "Wireless.h"
#include "MIC_Speech.h"
#include "./lvgl_output/ui.h"
#include "./menu/menu_ui.h"
#include "lv_demo_music.h"
#include "driver/AIP33629/AiP33629.h"
#include "driver/SD_Card/SD_MMC.h"
#include <cmath>     
#include "driver/AiP33629/AiP33629_opt.h"  
#include "driver/Audio_Driver/PCM5101.h"
#include "driver/spiffs/spiffs_driver.h"

#define EXAMPLE_LCD_USE_EXTERNAL_INIT_CMD   (0)

using namespace esp_panel::drivers;
using namespace esp_panel::board;

static const char *TAG = "example";
#if EXAMPLE_LCD_USE_EXTERNAL_INIT_CMD
static const esp_panel_lcd_vendor_init_cmd_t external_init_cmd[] = {
//  {cmd, { data }, data_size, delay_ms}
    // {0xFF, (uint8_t []){0x77, 0x01, 0x00, 0x00, 0x13}, 5, 0},
    // {0xEF, (uint8_t []){0x08}, 1, 0},
    // {0xFF, (uint8_t []){0x77, 0x01, 0x00, 0x00, 0x10}, 5, 0},
    // ...
};
#endif // EXAMPLE_LCD_USE_EXTERNAL_INIT_CMD
void waterfall_light_task(void *pvParameters);
void switch_light(void *pvParameters);
// 封装读取MP3文件的函数
bool read_mp3_file(const char* mp3_file_path, uint8_t** data, size_t* file_size) {
    ESP_LOGI(TAG, "Reading MP3 file: %s", mp3_file_path);
    
    // 打开MP3文件
    FILE* mp3_file = Open_File(mp3_file_path);
    if (mp3_file == NULL) {
        ESP_LOGE(TAG, "Failed to open MP3 file!");
        return false;
    }
    
    // 获取文件大小
    fseek(mp3_file, 0, SEEK_END);
    long file_len = ftell(mp3_file);
    fseek(mp3_file, 0, SEEK_SET);
    
    // 分配内存
    *data = (uint8_t*)malloc(file_len);
    if (*data == NULL) {
        ESP_LOGE(TAG, "Failed to allocate memory for MP3 file!");
        fclose(mp3_file);
        return false;
    }
    
    // 读取文件内容
    size_t bytes_read = fread(*data, 1, file_len, mp3_file);
    if (bytes_read != (size_t)file_len) {
        ESP_LOGE(TAG, "Failed to read MP3 file completely! Read %zu bytes, expected %ld bytes", bytes_read, file_len);
        free(*data);
        fclose(mp3_file);
        return false;
    }
    
    // 关闭文件
    fclose(mp3_file);
    
    // 设置输出参数
    *file_size = file_len;
    
    ESP_LOGI(TAG, "Successfully read MP3 file! Size: %zu bytes", *file_size);
    return true;
}

// 查找并返回第一个MP3文件的完整路径
bool find_first_mp3_file(char* mp3_file_path, size_t path_size) {
    // 定义MP3文件存储数组
    #define MAX_MP3_FILES 10
    char mp3_files[MAX_MP3_FILES][100];
    
    // 查找SD卡中的MP3文件
    uint16_t found_files = Folder_retrieval("/sdcard", ".mp3", mp3_files, MAX_MP3_FILES);
    
    if (found_files > 0) {
        ESP_LOGI(TAG, "Found %d MP3 files!", found_files);
        
        // 构建完整路径
        snprintf(mp3_file_path, path_size, "/sdcard/%s", mp3_files[0]);
        return true;
    } else {
        ESP_LOGW(TAG, "No MP3 files found on SD card!");
        return false;
    }
}

void breath_light(){
 ESP_LOGI(TAG, "Testing AIP33629 driver...");
    esp_err_t ret = AiP33629_init();
    if (ret == ESP_OK) {
        ESP_LOGI(TAG, "AIP33629 init success!");
        
        // 简单测试：清空显示
        ret = AiP33629_I2C_Write_144(0x00);
        if (ret == ESP_OK) {
            ESP_LOGI(TAG, "AIP33629 clear display success!");
        } else {
            ESP_LOGE(TAG, "AIP33629 clear display failed: %s", esp_err_to_name(ret));
        }
        
        // 测试使用封装好的AiP33629_Control_Single_LED函数单独点亮一个灯
        // 该函数提供了更简单的接口，直接通过LED编号和RGB亮度控制单个灯
        
        ESP_LOGI(TAG, "Testing single LED control using AiP33629_Control_Single_LED...");
        
        // 点亮灯1为红色
        ret = AiP33629_Control_Single_LED(1, 255, 0, 0);  // LED1, R=255, G=0, B=0
        if (ret == ESP_OK) {
            ESP_LOGI(TAG, "Successfully set LED1 to red!");
        } else {
            ESP_LOGE(TAG, "Failed to control LED1: %s", esp_err_to_name(ret));
        }
        
        vTaskDelay(2000 / portTICK_PERIOD_MS);  // 保持2秒
        
        // 点亮灯4为绿色
        ret = AiP33629_Control_Single_LED(4, 0, 255, 0);  // LED4, R=0, G=255, B=0
        if (ret == ESP_OK) {
            ESP_LOGI(TAG, "Successfully set LED4 to green!");
        } else {
            ESP_LOGE(TAG, "Failed to control LED4: %s", esp_err_to_name(ret));
        }
        
        vTaskDelay(2000 / portTICK_PERIOD_MS);  // 保持2秒
        
        // 点亮灯7为蓝色
        ret = AiP33629_Control_Single_LED(7, 0, 0, 255);  // LED7, R=0, G=0, B=255
        if (ret == ESP_OK) {
            ESP_LOGI(TAG, "Successfully set LED7 to blue!");
        } else {
            ESP_LOGE(TAG, "Failed to control LED7: %s", esp_err_to_name(ret));
        }
        
        // 保持灯亮一段时间
        vTaskDelay(5000 / portTICK_PERIOD_MS);
        
        // 熄灭所有灯
        ESP_LOGI(TAG, "Turning off all LEDs...");
        ret = AiP33629_I2C_Write_144(0x00);
        if (ret == ESP_OK) {
            ESP_LOGI(TAG, "Successfully turned off all LEDs!");
        } else {
            ESP_LOGE(TAG, "Failed to turn off all LEDs: %s", esp_err_to_name(ret));
        }
        
        // 测试完后删除任务
        ESP_LOGI(TAG, "Test completed, deleting task...");
        vTaskDelete(NULL);
        
    } else {
        ESP_LOGE(TAG, "AIP33629 init failed: %s", esp_err_to_name(ret));
        // 初始化失败，删除任务
        vTaskDelete(NULL);
    }
}

// 呼吸灯任务函数
void breath_light_task(void *pvParameters)
{
    ESP_LOGI(TAG, "Breath light task started");
    breath_light();
    // 注意：由于breath_light函数内部调用了包含无限循环的AiP33629_All_LEDs_Continuous_Breath函数
    // 所以该任务会一直运行，不会到达这里
}

// 定义LED呼吸状态结构体
// 定义LED呼吸状态结构体
typedef struct {
    uint8_t led_num;     // LED编号
    int current_brightness;  // 当前亮度
    int step;           // 当前步骤
    int direction;      // 亮度变化方向 (1=增加, -1=减少)
} LedState;

// 加载灯任务函数
void loading_light_task(void *pvParameters)
{
    ESP_LOGI(TAG, "Loading light task started");
    
    esp_err_t ret = AiP33629_init();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "AIP33629 init failed: %s", esp_err_to_name(ret));
        vTaskDelete(NULL);
        return;
    }
    //9,6,10,13,7,5,8,11,12
    //5,2,6,9,3,1,4,7,8
    // LED物理圆形排列顺序
    uint8_t led_sequence[9] = {5,2,6,9,3,1,4,7,8};
    int num_leds = sizeof(led_sequence) / sizeof(led_sequence[0]);
    
    // 加载灯参数
    int rotation_speed = 10;  // 旋转速度，单位ms
    int brightness = 255;  // 最大亮度
    
    // 正序和倒序同时启动LED，直到中间位置，每个LED有亮度渐变效果，并且点亮后保持常亮
    // 先清空所有LED
    AiP33629_I2C_Write_144(0x00);
    
    int middle = num_leds / 2;  // 中间位置索引
    
    // 正序和倒序同时启动LED，每轮启动一对
    for (int i = 0; i < middle; i++) {
        int led_positive = led_sequence[i];      // 正序第i个LED
        int led_reverse = led_sequence[num_leds - 1 - i];  // 倒序第i个LED
        
        // 亮度从0逐渐增加到最大亮度（加快渐变速度）
        for (int b = 0; b <= brightness; b += 10) {  // 每次增加20的亮度，加快渐变速度
            // 以当前亮度点亮正序和倒序的LED（蓝色），保持之前已点亮的LED常亮
            AiP33629_Control_Single_LED(led_positive, 0, 0, b);
            AiP33629_Control_Single_LED(led_reverse, 0, 0, b);
            
            // 添加延迟控制亮度变化速度
            vTaskDelay(5 / portTICK_PERIOD_MS);  // 5ms延迟，加快渐变速度
        }
        
        // 保持当前状态一段时间，然后继续点亮下一对LED
        vTaskDelay(rotation_speed / portTICK_PERIOD_MS);
    }
    
    // 点亮中间的LED（仅当LED数量为奇数时）
    if (num_leds % 2 != 0) {
        int middle_led = led_sequence[middle];
        
        // 亮度从0逐渐增加到最大亮度
        for (int b = 0; b <= brightness; b += 20) {
            AiP33629_Control_Single_LED(middle_led, 0, 0, b);
            vTaskDelay(5 / portTICK_PERIOD_MS);
        }
        
        vTaskDelay(rotation_speed / portTICK_PERIOD_MS);
    }
    
    // 所有LED点亮完成后保持常亮，不再清空
    ESP_LOGI(TAG, "All LEDs are now on and will remain lit");
    
    // 任务完成后删除自身
    ESP_LOGI(TAG, "Loading light task completed");
    xTaskCreate(
        waterfall_light_task,
        "waterfall_light_task",
        4096,  // 增加栈大小以解决栈溢出问题
        NULL,
        1,
        NULL
    );
    vTaskDelete(NULL);
}

// 彩色流水灯函数 - 三个灯流水效果，类似虫子从洞口进出
void switch_light(void *pvParameters)
{
    ESP_LOGI(TAG, "Switch light task started");
    
    esp_err_t ret = AiP33629_init();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "AIP33629 init failed: %s", esp_err_to_name(ret));
        vTaskDelete(NULL);
        return;
    }
    
    // LED物理圆形排列顺序 - 使用用户指定的顺序
    uint8_t led_sequence[9] = {5,2,6,9,3,1,4,7,8};
    int num_leds = sizeof(led_sequence) / sizeof(led_sequence[0]);
    const int bug_length = 3;  // 虫子长度为3个灯
    
    // 定义七种颜色的RGB值：红、黄、蓝、绿、粉、橙、紫
    struct Color {
        uint8_t r;
        uint8_t g;
        uint8_t b;
        const char* name;
    };
    
    Color colors[] = {
        {255, 0, 0, "Red"},       // 红色
        {255, 255, 0, "Yellow"},  // 黄色
        {0, 0, 255, "Blue"},      // 蓝色
        {0, 255, 0, "Green"},     // 绿色
        {255,105,180,"Pink"},    // 粉色
        {255, 165, 0, "Orange"},  // 橙色
        {128, 0, 128, "Purple"}   // 紫色
    };
    int num_colors = sizeof(colors) / sizeof(colors[0]);
    
    // 流水灯参数
    int flow_speed = 0;  // 流水速度，单位ms
    int brightness = 255;  // 最大亮度
    int fade_step = 15;     // 亮度渐变步长 (减小步长，使渐变更平滑)
    int fade_delay = 10;   // 亮度渐变延迟，单位ms (增加延迟，使渐变更缓慢)
    
    // 清空所有LED
    AiP33629_I2C_Write_144(0x00);
    
    // 七种颜色轮流跑一轮流水灯
    for (int color_idx = 0; color_idx < num_colors; color_idx++) {
        Color current_color = colors[color_idx];


        /* 2. 虫子整体流动：头部点亮，尾部熄灭 */
        for (int head = 0; head < num_leds; head++) {
            int tail = head - bug_length;         // 即将离开虫子的那颗

            /* 点亮新头部 */
            for (int b = 0; b <= brightness; b += fade_step) {
                uint8_t r = (uint8_t)(current_color.r * b / brightness);
                uint8_t g = (uint8_t)(current_color.g * b / brightness);
                uint8_t bl= (uint8_t)(current_color.b * b / brightness);
                AiP33629_Control_Single_LED(led_sequence[head], r, g, bl);
                vTaskDelay(fade_delay / portTICK_PERIOD_MS);
            }
            vTaskDelay(flow_speed / portTICK_PERIOD_MS);

            /* 熄灭旧尾部 */
            if (tail >= 0) {
                for (int b = brightness; b >= 0; b -= fade_step) {
                    uint8_t r = (uint8_t)(current_color.r * b / brightness);
                    uint8_t g = (uint8_t)(current_color.g * b / brightness);
                    uint8_t bl= (uint8_t)(current_color.b * b / brightness);
                    AiP33629_Control_Single_LED(led_sequence[tail], r, g, bl);
                    vTaskDelay(fade_delay / portTICK_PERIOD_MS);
                }
                AiP33629_Control_Single_LED(led_sequence[tail], 0, 0, 0);
            }
        }

        /* 3. 虫子进入洞口：3→2→1 颗灯 */
            /* 3. 虫子进入洞口：3→2→1 颗灯（顺序从尾巴到头部） */
        int first_tail = num_leds - bug_length;   // 虫子尾巴当前索引
        for (int off = 0; off < bug_length; off++) {
            int tail_idx = first_tail + off;      // 从尾巴往头部逐个熄灭
            for (int b = brightness; b >= 0; b -= fade_step) {
                uint8_t r = (uint8_t)(current_color.r * b / brightness);
                uint8_t g = (uint8_t)(current_color.g * b / brightness);
                uint8_t bl= (uint8_t)(current_color.b * b / brightness);
                AiP33629_Control_Single_LED(led_sequence[tail_idx], r, g, bl);
                vTaskDelay(fade_delay / portTICK_PERIOD_MS);
            }
            AiP33629_Control_Single_LED(led_sequence[tail_idx], 0, 0, 0);
            vTaskDelay(flow_speed * 2 / portTICK_PERIOD_MS);
        }
        
        // 每个颜色之间的短暂延迟
        vTaskDelay(200 / portTICK_PERIOD_MS);
        
        // 清空所有LED，准备下一个颜色
        AiP33629_I2C_Write_144(0x00);
    }
    
    ESP_LOGI(TAG, "Switch light task completed");
    
    // 创建新的任务而不是直接调用函数，避免栈溢出
    xTaskCreate(
        waterfall_light_task,
        "waterfall_light_task",
        4096,  // 足够的栈大小
        NULL,
        1,
        NULL
    );
    
    // 任务完成后删除自身
    vTaskDelete(NULL);
}

// 流水灯任务函数
void waterfall_light_task(void *pvParameters)
{
    ESP_LOGI(TAG, "Waterfall light task started");
    
    esp_err_t ret = AiP33629_init();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "AIP33629 init failed: %s", esp_err_to_name(ret));
        vTaskDelete(NULL);
        return;
    }
    
    // 记录任务开始时间
    TickType_t start_time = xTaskGetTickCount();
    const TickType_t total_duration = pdMS_TO_TICKS(15000); // 15秒
// 用户可以根据上面的测试结果调整这个顺序
    //8  5 2 9  6  3  7 4 1
    // uint8_t led_sequence[9] = {4, 1, 8, 5, 2, 9, 6, 3, 7};
    // 优化LED序列，按物理圆形排列以增强波浪效果
    uint8_t led_sequence[9] = {1, 2, 3, 4, 5, 6, 7, 8, 9};
    
    int max_steps = 80;     // 减少步骤数，加快动画速度（80步 × 15ms/步 = 1200ms = 1.2秒）
    int stagger_steps = 0;  // 不需要起始偏移，正弦波相位已经处理
    
    // 初始化LED状态数组
    LedState led_states[9];
    for (int i = 0; i < 9; i++) {
        led_states[i].led_num = led_sequence[i];
        led_states[i].step = i * stagger_steps;  // 每个LED的起始步骤不同，形成交错效果
        led_states[i].direction = 1;
    }
    
    // 创建144字节的缓冲区
    uint8_t buffer[144] = {0};
    
    // 定义LED与GRID/SEG的映射关系
    typedef struct {
        uint8_t grid_r;  // 红色通道GRID
        uint8_t grid_g;  // 绿色通道GRID
        uint8_t grid_b;  // 蓝色通道GRID
        uint8_t seg;     // SEG编号
    } LedMapping;
    
    // 9个LED的映射关系
    const LedMapping led_mappings[9] = {
        {0, 1, 2, 0},   // LED1: GRID1-3, SEG1
        {3, 4, 5, 0},   // LED2: GRID4-6, SEG1
        {6, 7, 8, 0},   // LED3: GRID7-9, SEG1
        {0, 1, 2, 3},   // LED4: GRID1-3, SEG4
        {3, 4, 5, 3},   // LED5: GRID4-6, SEG4
        {6, 7, 8, 3},   // LED6: GRID7-9, SEG4
        {0, 1, 2, 6},   // LED7: GRID1-3, SEG7
        {3, 4, 5, 6},   // LED8: GRID4-6, SEG7
        {6, 7, 8, 6}    // LED9: GRID7-9, SEG7
    };
    
    // 计算指定LED的RGB通道在144字节缓冲区中的偏移量
    auto get_led_offset = [&led_mappings](uint8_t led_num, uint8_t color) -> uint16_t {
        if (led_num < 1 || led_num > 9) {
            return 0;
        }
        
        const LedMapping &mapping = led_mappings[led_num - 1];
        uint8_t grid;
        
        switch (color) {
            case 0: grid = mapping.grid_r; break;  // 红色
            case 1: grid = mapping.grid_g; break;  // 绿色
            case 2: grid = mapping.grid_b; break;  // 蓝色
            default: return 0;
        }
        
        // 计算偏移量: GRID(0-8) * 16 + SEG(0-15)
        return grid * 16 + mapping.seg;
    };
    
    // 【最开始】缓慢点亮所有LED
    ESP_LOGI(TAG, "Slowly turning on all LEDs...");
    for (int b = 0; b <= 80; b += 5) {  // 缓慢增加亮度
        // 清空缓冲区
        memset(buffer, 0, sizeof(buffer));
        
        // 设置所有灯的RGB值为白色
        for (int i = 0; i < 9; i++) {
            buffer[get_led_offset(led_states[i].led_num, 0)] = b;  // 红色
            buffer[get_led_offset(led_states[i].led_num, 1)] = b;  // 绿色
            buffer[get_led_offset(led_states[i].led_num, 2)] = b;  // 蓝色
        }
        
        // 批量写入缓冲区数据
        AiP33629_I2C_Write_144_Data(buffer);
        
        vTaskDelay(10 / portTICK_PERIOD_MS);  // 10ms延迟，控制亮起来的速度
    }
    
    // 执行流水灯效果，持续15秒
    // 使用共享的颜色计数器，确保所有LED颜色变化同步
    static uint32_t global_color_step = 0;
    
    while (xTaskGetTickCount() - start_time < total_duration) {
        // 更新总亮度波浪步骤和全局颜色步骤
        static uint32_t total_brightness_step = 0;
        total_brightness_step++;
        global_color_step++;
        
        // 清空缓冲区
        memset(buffer, 0, sizeof(buffer));

        // 同时更新所有LED的亮度和颜色，形成平滑的渐变效果
        for (int i = 0; i < 9; i++) {
            uint8_t r, g, b;
            
            // 平滑的总亮度波浪效果：使用单个正弦波，避免过度增强对比度
            float led_total_phase = (float)i * (2 * M_PI / 9);  // 9个LED，均匀分布相位
            float total_brightness_sin = sin((float)total_brightness_step / 100.0 * 2 * M_PI + led_total_phase);  // 降低频率，使波浪更平滑
            float led_total_brightness_factor = (total_brightness_sin + 1) / 2;  // 平滑的亮度因子，0-1范围
            
            // 使用HSL颜色空间实现平滑的彩虹渐变
            // 使用全局颜色步骤确保所有LED的颜色变化同步
            float hue = (float)global_color_step / 200.0 + (float)i / 9;  // 缓慢的色相变化，每个LED有轻微偏移
            if (hue > 1.0) hue -= 1.0;
            
            // 固定饱和度为0.8，亮度为0.6，确保颜色鲜艳且不刺眼
            float saturation = 0.8;
            float lightness = 0.6;
            
            // HSL转RGB
            float c = (1.0 - fabs(2.0 * lightness - 1.0)) * saturation;
            float x = c * (1.0 - fabs(fmod(hue * 6.0, 2.0) - 1.0));
            float m = lightness - c / 2.0;
            
            float r_f, g_f, b_f;
            
            if (hue < 1.0/6.0) {
                r_f = c; g_f = x; b_f = 0;
            } else if (hue < 2.0/6.0) {
                r_f = x; g_f = c; b_f = 0;
            } else if (hue < 3.0/6.0) {
                r_f = 0; g_f = c; b_f = x;
            } else if (hue < 4.0/6.0) {
                r_f = 0; g_f = x; b_f = c;
            } else if (hue < 5.0/6.0) {
                r_f = x; g_f = 0; b_f = c;
            } else {
                r_f = c; g_f = 0; b_f = x;
            }
            
            // 转换为0-255范围，并应用总亮度因子
            r = (uint8_t)(((r_f + m) * 255) * led_total_brightness_factor);
            g = (uint8_t)(((g_f + m) * 255) * led_total_brightness_factor);
            b = (uint8_t)(((b_f + m) * 255) * led_total_brightness_factor);
            
            // 设置缓冲区中对应LED的RGB颜色
            buffer[get_led_offset(led_states[i].led_num, 0)] = r;  // 红色
            buffer[get_led_offset(led_states[i].led_num, 1)] = g;  // 绿色
            buffer[get_led_offset(led_states[i].led_num, 2)] = b;  // 蓝色
        }
        
        // 批量写入缓冲区数据
        AiP33629_I2C_Write_144_Data(buffer);
        
        // 添加任务延迟，控制动画速度
        vTaskDelay(20 / portTICK_PERIOD_MS);
    }
    
    // 【结束时】缓慢熄灭所有LED
    ESP_LOGI(TAG, "Slowly turning off all LEDs...");
    
    for (int b = 255; b >= 0; b -= 5) {  // 缓慢降低亮度
        // 清空缓冲区
        memset(buffer, 0, sizeof(buffer));
        
        for (int i = 0; i < 9; i++) {
            // 保持最后时刻的颜色
            uint8_t r, g, bl;
            // 计算最后时刻的颜色
            float time_factor = (float)led_states[i].step / max_steps * 2 * M_PI;
            float phase = (float)i * (2 * M_PI / 9);
            
            r = (uint8_t)((sin(time_factor + phase + 0) + 1) / 2 * b);
            g = (uint8_t)((sin(time_factor + phase + 2 * M_PI / 3) + 1) / 2 * b);
            bl = (uint8_t)((sin(time_factor + phase + 4 * M_PI / 3) + 1) / 2 * b);
            
            // 设置缓冲区中对应LED的RGB颜色
            buffer[get_led_offset(led_states[i].led_num, 0)] = r;  // 红色
            buffer[get_led_offset(led_states[i].led_num, 1)] = g;  // 绿色
            buffer[get_led_offset(led_states[i].led_num, 2)] = bl; // 蓝色
        }
        
        // 批量写入缓冲区数据
        AiP33629_I2C_Write_144_Data(buffer);
        
        vTaskDelay(10 / portTICK_PERIOD_MS);  // 10ms延迟，控制熄灭的速度
    }
    
    // 确保所有LED完全熄灭
    AiP33629_I2C_Write_144(0x00);
    ESP_LOGI(TAG, "Waterfall light task completed after 15 seconds");
    
    // 创建新的任务而不是直接调用函数，避免栈溢出
    xTaskCreate(
        switch_light,
        "switch_light_task",
        4096,  // 足够的栈大小
        NULL,
        1,
        NULL
    );
    
    // 任务完成后删除自身
    vTaskDelete(NULL);
}

extern "C" void app_main()
{
    // 【系统启动时】首次内存监控
    uint32_t total_ram = heap_caps_get_total_size(MALLOC_CAP_INTERNAL);
    uint32_t free_ram = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
    ESP_LOGW(TAG, "[SYSTEM START] Total=%lu bytes, Free=%lu bytes, Used=%d%%", 
             total_ram, free_ram, (int)((total_ram - free_ram) * 100 / total_ram));
    
    Board *board = new Board();
    assert(board);

    // 【创建Board实例后】内存监控
    total_ram = heap_caps_get_total_size(MALLOC_CAP_INTERNAL);
    free_ram = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
    ESP_LOGW(TAG, "[AFTER Board new] Total=%lu bytes, Free=%lu bytes, Used=%d%%", 
             total_ram, free_ram, (int)((total_ram - free_ram) * 100 / total_ram));

    ESP_LOGI(TAG, "Initializing board");
    
    // 【board->init()前】内存监控
    total_ram = heap_caps_get_total_size(MALLOC_CAP_INTERNAL);
    free_ram = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
    ESP_LOGW(TAG, "[BEFORE board->init] Total=%lu bytes, Free=%lu bytes, Used=%d%%", 
             total_ram, free_ram, (int)((total_ram - free_ram) * 100 / total_ram));
    
    ESP_UTILS_CHECK_FALSE_EXIT(board->init(), "Board init failed");
    
    // 【board->init()后】内存监控
    total_ram = heap_caps_get_total_size(MALLOC_CAP_INTERNAL);
    free_ram = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
    ESP_LOGW(TAG, "[AFTER board->init] Total=%lu bytes, Free=%lu bytes, Used=%d%%", 
             total_ram, free_ram, (int)((total_ram - free_ram) * 100 / total_ram));

#if LVGL_PORT_AVOID_TEARING_MODE
    {
        auto lcd = board->getLCD();
        // When avoid tearing function is enabled, the frame buffer number should be set in the board driver
        lcd->configFrameBufferNumber(LVGL_PORT_DISP_BUFFER_NUM);
#   if ESP_PANEL_DRIVERS_BUS_ENABLE_RGB && CONFIG_IDF_TARGET_ESP32S3
        auto lcd_bus = lcd->getBus();
        /**
         * As the anti-tearing feature typically consumes more PSRAM bandwidth, for the ESP32-S3, we need to utilize the
         * "bounce buffer" functionality to enhance the RGB data bandwidth.
         * This feature will consume `bounce_buffer_size * bytes_per_pixel * 2` of SRAM memory.
         */
        if (lcd_bus->getBasicAttributes().type == ESP_PANEL_BUS_TYPE_RGB) {
            static_cast<BusRGB *>(lcd_bus)->configRGB_BounceBufferSize(lcd->getFrameWidth() * 10);
        }
#   endif
    }
#endif // LVGL_PORT_AVOID_TEARING_MODE

#if EXAMPLE_LCD_USE_EXTERNAL_INIT_CMD
    ESP_LOGI(TAG, "Using external LCD init command");
    {
        auto lcd = board->getLCD();
        ESP_UTILS_CHECK_FALSE_EXIT(
            lcd->configVendorCommands(external_init_cmd, sizeof(external_init_cmd) / sizeof(external_init_cmd[0])),
            "LCD init failed"
        );
    }
    /**
     * In addition, you can also get handles to any other devices (like touch) and use `config*()` functions to
     * configure or replace default parameters, but this must be completed before `board->begin()`
     */
#endif // EXAMPLE_LCD_USE_EXTERNAL_INIT_CMD

    // 【board->begin()前】内存监控
    total_ram = heap_caps_get_total_size(MALLOC_CAP_INTERNAL);
    free_ram = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
    ESP_LOGW(TAG, "[BEFORE board->begin] Total=%lu bytes, Free=%lu bytes, Used=%d%%", 
             total_ram, free_ram, (int)((total_ram - free_ram) * 100 / total_ram));
    
    ESP_UTILS_CHECK_FALSE_EXIT(board->begin(), "Board begin failed");
    
    // 【board->begin()后】内存监控
    total_ram = heap_caps_get_total_size(MALLOC_CAP_INTERNAL);
    free_ram = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
    ESP_LOGW(TAG, "[AFTER board->begin] Total=%lu bytes, Free=%lu bytes, Used=%d%%", 
             total_ram, free_ram, (int)((total_ram - free_ram) * 100 / total_ram));

    ESP_LOGI(TAG, "Initializing LVGL");
    
    // 【lvgl_port_init()前】内存监控
    total_ram = heap_caps_get_total_size(MALLOC_CAP_INTERNAL);
    free_ram = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
    ESP_LOGW(TAG, "[BEFORE lvgl_port_init] Total=%lu bytes, Free=%lu bytes, Used=%d%%", 
             total_ram, free_ram, (int)((total_ram - free_ram) * 100 / total_ram));
    
    ESP_UTILS_CHECK_FALSE_EXIT(lvgl_port_init(board->getLCD(), board->getTouch()), "LVGL init failed");
    
    // 【lvgl_port_init()后】内存监控
    total_ram = heap_caps_get_total_size(MALLOC_CAP_INTERNAL);
    free_ram = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
    ESP_LOGW(TAG, "[AFTER lvgl_port_init] Total=%lu bytes, Free=%lu bytes, Used=%d%%", 
             total_ram, free_ram, (int)((total_ram - free_ram) * 100 / total_ram));

    ESP_LOGI(TAG, "Creating UI");
    
    // 初始化SPIFFS
    ESP_LOGI(TAG, "Initializing SPIFFS");
    ESP_UTILS_CHECK_FALSE_EXIT(spiffs_init(NULL), "SPIFFS init failed");
    
    // 列出SPIFFS中的文件
    ESP_LOGI(TAG, "Listing files in SPIFFS");
    spiffs_list_files();
    
    // 初始化音频驱动
    ESP_LOGI(TAG, "Initializing Audio Driver");
    Audio_Init();
    Volume_adjustment(Volume_MAX);
    // 播放justthetwoofus.mp3文件
    // ESP_LOGI(TAG, "Playing justthetwoofus.mp3 file");
    // spiffs_play_music("justthetwoofus.mp3");
    
    // Wireless_Init 前的内存情况
    total_ram = heap_caps_get_total_size(MALLOC_CAP_INTERNAL);
    free_ram = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
    uint8_t used_percent = (uint8_t)((1 - (float)free_ram / total_ram) * 100);
    ESP_LOGW(TAG, "[BEFORE] Wireless_Init: Total=%u bytes, Free=%u bytes, Used=%u%%", total_ram, free_ram, used_percent);

    Wireless_Init();
    vTaskDelay(pdMS_TO_TICKS(200));  // 短暂延迟释放内存
    
    // Wireless_Init 后的内存情况
    total_ram = heap_caps_get_total_size(MALLOC_CAP_INTERNAL);
    free_ram = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
    used_percent = (uint8_t)((1 - (float)free_ram / total_ram) * 100);
    ESP_LOGW(TAG, "[AFTER] Wireless_Init: Total=%u bytes, Free=%u bytes, Used=%u%%", total_ram, free_ram, used_percent);

    /* Lock the mutex due to the LVGL APIs are not thread-safe */
    lvgl_port_lock(-1);
    
    // menu_ui_init 前的内存情况
    total_ram = heap_caps_get_total_size(MALLOC_CAP_INTERNAL);
    free_ram = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
    used_percent = (uint8_t)((1 - (float)free_ram / total_ram) * 100);
    ESP_LOGW(TAG, "[BEFORE] menu_ui_init: Total=%u bytes, Free=%u bytes, Used=%u%%", total_ram, free_ram, used_percent);

    // lv_demo_widgets();
    // lv_demo_benchmark();
    //ui_init();
    menu_ui_init();
    lv_knob_menu_register();
    
    // menu_ui_init 后的内存情况
    total_ram = heap_caps_get_total_size(MALLOC_CAP_INTERNAL);
    free_ram = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
    used_percent = (uint8_t)((1 - (float)free_ram / total_ram) * 100);
    ESP_LOGW(TAG, "[AFTER] menu_ui_init: Total=%u bytes, Free=%u bytes, Used=%u%%", total_ram, free_ram, used_percent);

    //lv_disp_load_scr(lv_demo_music());


    //lv_demo_stress();

    /* Release the mutex */
    lvgl_port_unlock();
    
    // 延迟初始化非关键组件，避免内存峰值过高
    ESP_LOGI(TAG, "Starting delayed initialization sequence...");
    
    // SD_Init 前的内存情况（如果启用）
    if (0) { // 如果启用SD_Init，将0改为1
        total_ram = heap_caps_get_total_size(MALLOC_CAP_INTERNAL);
        free_ram = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
        used_percent = (uint8_t)((1 - (float)free_ram / total_ram) * 100);
        ESP_LOGW(TAG, "[BEFORE] SD_Init: Total=%u bytes, Free=%u bytes, Used=%u%%", total_ram, free_ram, used_percent);
        
        SD_Init();
        
        total_ram = heap_caps_get_total_size(MALLOC_CAP_INTERNAL);
        free_ram = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
        used_percent = (uint8_t)((1 - (float)free_ram / total_ram) * 100);
        ESP_LOGW(TAG, "[AFTER] SD_Init: Total=%u bytes, Free=%u bytes, Used=%u%%", total_ram, free_ram, used_percent);
    }
    vTaskDelay(pdMS_TO_TICKS(200));  // 短暂延迟释放内存
    
    // Audio system was already initialized earlier
    ESP_LOGI(TAG, "Audio system was already initialized earlier");
    vTaskDelay(pdMS_TO_TICKS(200));  // 短暂延迟释放内存
    

    
    // ESP_ERROR_CHECK(mic_raw_init());  // ① 先初始化
    // mic_raw_start();                  // ② 再启动任务
    
    // 创建流水灯任务
    /*xTaskCreate(
        waterfall_light_task,
        "waterfall_light_task",
        4096,  // 增加栈大小以解决栈溢出问题
        NULL,
        5,
        NULL
    );*/
    
    // 创建加载灯任务
    xTaskCreate(
        loading_light_task,
        "loading_light_task",
        4096,  // 栈大小
        NULL,
        1,
        NULL
    );
    
   
    
    ESP_LOGI(TAG, "Main thread continues running");
    // 主线程可以继续执行其他任务
    while (1) {
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}