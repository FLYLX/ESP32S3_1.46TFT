#include "lvgl.h"
#include "knob.h"         
#include "esp_lib_utils.h"
#include "../../lvgl_output/ui.h"
#include "esp_log.h"
#include "esp_system.h"
#include "driver/gpio.h"

#include "driver/pcnt.h"
#include "PCM5101.h"
#include "../../demos/music/lv_demo_music.h"

//knob driver
static knob_handle_t g_knob = NULL;
static int32_t       g_enc_diff = 0;   // 累计步数
static lv_indev_t   *g_knob_indev = NULL;

static uint32_t last_tick    = 0;
const  uint32_t INTERVAL_MS  = 500;   // 500 ms 内只响应一次
static bool     g_btn_pressed = false;   
static bool music_paused = true;   /* 初始状态：暂停 */
static uint32_t last_btn_tick = 0; /* 简单消抖 */
static void knob_read(lv_indev_drv_t *drv, lv_indev_data_t *data)
{
    uint32_t now = lv_tick_get();
    if (g_btn_pressed) {
        g_btn_pressed = false;
        if (now - last_btn_tick < 200) return;          /* 50 ms 消抖 */
        last_btn_tick = now;

        if (music_paused) {
            _lv_demo_music_play(0);   /* 0 = 继续当前曲目 */
            music_paused = false;
        } else {
            _lv_demo_music_pause();
            music_paused = true;
        }
    }
    (void)drv;
    if (g_enc_diff == 0) return;

    
    if (now - last_tick < INTERVAL_MS) {   
        g_enc_diff = 0;                    
        goto skip;
    }
    last_tick = now;

    if (g_enc_diff > 0) {
         // 增加音量，每次增加5，最大不超过Volume_MAX
         uint8_t new_volume = Volume + 5;
         if (new_volume > Volume_MAX) new_volume = Volume_MAX;
         Volume_adjustment(new_volume);
         ESP_LOGI("KNOB", "音量增加到: %d", new_volume);
         // 显示音量浮窗
         extern void _lv_demo_music_show_volume_popup(void);
         _lv_demo_music_show_volume_popup();
     }
     if (g_enc_diff < 0) {
         // 减少音量，每次减少5，最小不小于0
         uint8_t new_volume = (Volume > 5) ? (Volume - 5) : 0;
         Volume_adjustment(new_volume);
         ESP_LOGI("KNOB", "音量减少到: %d", new_volume);
         // 显示音量浮窗
         extern void _lv_demo_music_show_volume_popup(void);
         _lv_demo_music_show_volume_popup();
     }

skip:
    data->enc_diff = 0;
    data->state    = LV_INDEV_STATE_RELEASED;
    g_enc_diff     = 0;
}



static void knob_left_cb(void *k, void *u)
{
    g_enc_diff = g_enc_diff - 100;        
    ESP_LOGI("KNOB", "← Left  (diff=%ld)", g_enc_diff);
    (void)k; (void)u;
}

static void knob_right_cb(void *k, void *u)
{
    g_enc_diff++;
    ESP_LOGI("KNOB", "→ Right (diff=%ld)", g_enc_diff);
    (void)k; (void)u;
}

static void knob_button(void *k, void *u)
{
    g_btn_pressed = true;          
    ESP_LOGI("KNOB", "Button pressed");
}

void lv_knob_music_register(void)
{
    /* 1. 创建双GPIO旋钮 */
    dual_knob_config_t cfg = { 
        .gpio_encoder_a = 0, 
        .gpio_encoder_a1 = 6,  // 假设A1使用GPIO 5
        .gpio_encoder_b = 7, 
        .gpio_encoder_b1 = 3,  // 假设B1使用GPIO 6
        .gpio_button = 18 
    };
    g_knob = iot_dual_knob_create(&cfg);
    iot_knob_register_cb(g_knob, KNOB_LEFT,  knob_left_cb,  NULL);
    iot_knob_register_cb(g_knob, KNOB_RIGHT, knob_right_cb, NULL);
    iot_knob_register_cb(g_knob, KNOB_BUTTON, knob_button, NULL);

    /* 2. 注册为 LVGL ENCODER 设备 */
    static lv_indev_drv_t indev_drv_encoder;
    lv_indev_drv_init(&indev_drv_encoder);
    indev_drv_encoder.type        = LV_INDEV_TYPE_ENCODER;
    indev_drv_encoder.read_cb     = knob_read;
    g_knob_indev = lv_indev_drv_register(&indev_drv_encoder);

    /* 3. 挂到 music demo 已经建好的默认组 */
    lv_indev_set_group(g_knob_indev, lv_group_get_default());
}

void lv_knob_music_unregister(void)
{
    /* 1. 先取消所有回调函数，防止在删除过程中处理事件 */
    if (g_knob) {
        iot_knob_unregister_cb(g_knob, KNOB_LEFT);
        iot_knob_unregister_cb(g_knob, KNOB_RIGHT);
        iot_knob_unregister_cb(g_knob, KNOB_BUTTON);
    }

    /* 2. 从 LVGL 中移除输入设备 */
    if (g_knob_indev) {
        // 使用lv_indev_delete_safe确保安全删除输入设备
        lv_indev_delete(g_knob_indev); // 删除输入设备实例
        g_knob_indev = NULL;
    }

    /* 3. 销毁底层 IoT 旋钮实例 */
    if (g_knob) {
        iot_knob_delete(g_knob);
        g_knob = NULL;
    }

    /* 3. 清理其他资源 */
    g_enc_diff = 0;
    g_btn_pressed = false;
    last_tick = 0;
    last_btn_tick = 0;
    music_paused = true; // 恢复默认状态
}


//clock driver
static knob_handle_t g_knob_clock = NULL;
static int32_t       g_clock_enc_diff = 0;   // 累计步数
static lv_indev_t   *g_knob_clock_indev = NULL;

static uint32_t last_clock_tick    = 0;
static bool     g_clock_btn_pressed = false;   
static uint32_t last_clock_btn_tick = 0; /* 简单消抖 */

// 时钟控制相关变量
static int current_hour = 12;   // 当前小时
static int current_minute = 0;   // 当前分钟
static bool is_setting_hour = false; // 时钟设置模式：true=设置小时，false=设置分钟 - 默认控制分钟

// 时钟旋钮的输入设备读取函数
static void knob_clock_read(lv_indev_drv_t *drv, lv_indev_data_t *data)
{
    uint32_t now = lv_tick_get();
    if (g_clock_btn_pressed) {
        g_clock_btn_pressed = false;
        if (now - last_clock_btn_tick < 500) return;          /* 500 ms 消抖，防止误触 */
        last_clock_btn_tick = now;

        // 按钮按下切换设置模式（小时/分钟）
        is_setting_hour = !is_setting_hour;
        ESP_LOGI("KNOB_CLOCK", "Setting mode changed to %s", is_setting_hour ? "HOUR" : "MINUTE");
    }
    (void)drv;
    if (g_clock_enc_diff == 0) return;

    if (now - last_clock_tick < 50) {   // 降低响应间隔，使调节更流畅
        g_clock_enc_diff = 0;
        goto skip;
    }
    last_clock_tick = now;

    // 旋钮旋转的处理逻辑
    bool time_changed = false;
    if (g_clock_enc_diff > 0) {
        // 右旋
        if (is_setting_hour) {
            current_hour = (current_hour + 1) % 12;
            if (current_hour == 0) current_hour = 12;
            time_changed = true;
        } else {
            current_minute = (current_minute + 1) % 60;
            time_changed = true;
        }
        ESP_LOGI("KNOB_CLOCK", "Clock encoder turned right - Time: %02d:%02d", current_hour, current_minute);
    }
    if (g_clock_enc_diff < 0) {
        // 左旋
        if (is_setting_hour) {
            current_hour = (current_hour - 1 + 12) % 12;
            if (current_hour == 0) current_hour = 12;
            time_changed = true;
        } else {
            current_minute = (current_minute - 1 + 60) % 60;
            time_changed = true;
        }
        ESP_LOGI("KNOB_CLOCK", "Clock encoder turned left - Time: %02d:%02d", current_hour, current_minute);
    }

    // 只有在时间实际改变时才更新模拟时钟显示
    if (time_changed) {
        ui_watch_analog_set_time(current_hour, current_minute);
    }

skip:
    data->enc_diff = 0;
    data->state    = LV_INDEV_STATE_RELEASED;
    g_clock_enc_diff = 0;
}

// 时钟旋钮左旋回调
static void knob_clock_left_cb(void *k, void *u)
{
    g_clock_enc_diff = g_clock_enc_diff - 100;        
    ESP_LOGI("KNOB_CLOCK", "← Clock Left  (diff=%ld)", g_clock_enc_diff);
    (void)k; (void)u;
}

// 时钟旋钮右旋回调
static void knob_clock_right_cb(void *k, void *u)
{
    g_clock_enc_diff++;        
    ESP_LOGI("KNOB_CLOCK", "→ Clock Right (diff=%ld)", g_clock_enc_diff);
    (void)k; (void)u;
}

// 时钟旋钮按钮回调
static void knob_clock_button(void *k, void *u)
{
    g_clock_btn_pressed = true;          
    ESP_LOGI("KNOB_CLOCK", "Clock Button pressed");
    (void)k; (void)u;
}

// 注册时钟旋钮功能
void lv_knob_clock_register(void)
{
    /* 1. 创建双GPIO旋钮 */
    dual_knob_config_t cfg = { 
        .gpio_encoder_a = 0, 
        .gpio_encoder_a1 = 6,  // 假设A1使用GPIO 5
        .gpio_encoder_b = 7, 
        .gpio_encoder_b1 = 3,  // 假设B1使用GPIO 6
        .gpio_button = 18 
    };
    g_knob_clock = iot_dual_knob_create(&cfg);
    iot_knob_register_cb(g_knob_clock, KNOB_LEFT,  knob_clock_left_cb,  NULL);
    iot_knob_register_cb(g_knob_clock, KNOB_RIGHT, knob_clock_right_cb, NULL);
    iot_knob_register_cb(g_knob_clock, KNOB_BUTTON, knob_clock_button, NULL);

    /* 2. 注册为 LVGL ENCODER 设备 */
    static lv_indev_drv_t indev_drv_encoder_clock;
    lv_indev_drv_init(&indev_drv_encoder_clock);
    indev_drv_encoder_clock.type        = LV_INDEV_TYPE_ENCODER;
    indev_drv_encoder_clock.read_cb     = knob_clock_read;
    g_knob_clock_indev = lv_indev_drv_register(&indev_drv_encoder_clock);

    /* 3. 挂到默认组 */
    lv_indev_set_group(g_knob_clock_indev, lv_group_get_default());
}

// 注销时钟旋钮功能
void lv_knob_clock_unregister(void)
{
    /* 1. 先取消所有回调函数，防止在删除过程中处理事件 */
    if (g_knob_clock) {
        iot_knob_unregister_cb(g_knob_clock, KNOB_LEFT);
        iot_knob_unregister_cb(g_knob_clock, KNOB_RIGHT);
        iot_knob_unregister_cb(g_knob_clock, KNOB_BUTTON);
    }

    /* 2. 从 LVGL 中移除输入设备 */
    if (g_knob_clock_indev) {
        // 使用lv_indev_delete_safe确保安全删除输入设备
        lv_indev_delete(g_knob_clock_indev); // 删除输入设备实例
        g_knob_clock_indev = NULL;
    }

    /* 3. 销毁底层 IoT 旋钮实例 */
    if (g_knob_clock) {
        iot_knob_delete(g_knob_clock);
        g_knob_clock = NULL;
    }

    /* 3. 清理其他资源 */
    g_clock_enc_diff = 0;
    g_clock_btn_pressed = false;
    last_clock_tick = 0;
    last_clock_btn_tick = 0;

}


// 应用类型定义
typedef enum {
    APP_CLOCK = 0,      // 时钟
    APP_WEATHER,        // 天气
    APP_MUSIC,          // 音乐播放器(耳机)
    APP_SETTINGS,       // 设置应用
    APP_COUNT           // 应用总数
} menu_app_t;

static menu_app_t current_app = APP_CLOCK;  // 当前选中的应用
static lv_obj_t *app_buttons[APP_COUNT];    // 应用按钮指针数组
static lv_obj_t *selection_box = NULL;      // 独立的选中框元素
static bool app_switch_requested = false;   // 应用切换请求标志
static menu_app_t app_to_switch = APP_CLOCK;// 要切换的应用

// 初始化应用按钮指针数组
static void menu_app_buttons_init(void) {
    // 从UI文件中获取应用面板指针
    extern lv_obj_t *ui_Panel4;  // 音乐应用(耳机)
    extern lv_obj_t *ui_Panel2;  // 时钟应用
    extern lv_obj_t *ui_Panel3;  // 天气应用
    extern lv_obj_t *ui_Panel7;  // 设置应用
    
    app_buttons[APP_CLOCK] = ui_Panel2;
    app_buttons[APP_WEATHER] = ui_Panel3;
    app_buttons[APP_MUSIC] = ui_Panel4;
    app_buttons[APP_SETTINGS] = ui_Panel7;
    
    // 重置所有panel的背景样式，因为我们使用独立的选中框
    for (int i = 0; i < APP_COUNT; i++) {
        if (app_buttons[i]) {
            lv_obj_set_style_bg_color(app_buttons[i], lv_color_hex(0xFFFFFF), LV_PART_MAIN);
            lv_obj_set_style_bg_opa(app_buttons[i], 0, LV_PART_MAIN);
        }
    }
}

// 自定义动画执行回调函数 - 设置X坐标
static void anim_cb_set_x(void * var, int32_t value) {
    if (!var) return;  // 安全检查
    lv_obj_t * obj = (lv_obj_t *)var;
    if (!lv_obj_is_valid(obj)) return;  // 检查对象是否有效
    lv_obj_set_x(obj, value);
}

// 自定义动画执行回调函数 - 设置Y坐标
static void anim_cb_set_y(void * var, int32_t value) {
    if (!var) return;  // 安全检查
    lv_obj_t * obj = (lv_obj_t *)var;
    if (!lv_obj_is_valid(obj)) return;  // 检查对象是否有效
    lv_obj_set_y(obj, value);
}

// 创建选中框
static void create_selection_box(void) {
    if (selection_box) return;  // 已经存在则不创建
    
    if (!app_buttons[current_app]) return;  // 当前应用按钮无效
    
    // 获取当前选中panel的父容器
    lv_obj_t *parent = lv_obj_get_parent(app_buttons[current_app]);
    if (!parent || !lv_obj_is_valid(parent)) return;
    
    // 创建选中框，作为父容器的子元素
    selection_box = lv_obj_create(parent);
    
    // 获取当前选中panel的位置和大小
    lv_area_t area;
    lv_obj_get_coords(app_buttons[current_app], &area);
    
    // 设置选中框的大小和位置
    lv_obj_set_size(selection_box, lv_area_get_width(&area), lv_area_get_height(&area));
    lv_obj_set_pos(selection_box, area.x1, area.y1);
    
    // 设置选中框样式
    lv_obj_set_style_bg_color(selection_box, lv_color_hex(0xB8B8B8), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(selection_box, 255, LV_PART_MAIN);
    lv_obj_set_style_border_width(selection_box, 0, LV_PART_MAIN);
    lv_obj_set_style_radius(selection_box, lv_obj_get_style_radius(app_buttons[current_app], LV_PART_MAIN), LV_PART_MAIN);
    
    // 设置选中框在最底层，不遮挡内容
    lv_obj_move_background(selection_box);
}

// 更新选中的应用高亮显示 - 实现选中框移动动画
static void menu_app_update_selection(void) {
    // 确保选中框存在
    create_selection_box();
    
    // 确保app_buttons和selection_box有效
    if (!app_buttons[current_app] || !selection_box || !lv_obj_is_valid(selection_box)) return;
    
    // 获取当前选中panel的位置
    lv_area_t area;
    lv_obj_get_coords(app_buttons[current_app], &area);
    
    // 获取选中框当前位置
    int32_t current_x = lv_obj_get_x(selection_box);
    int32_t current_y = lv_obj_get_y(selection_box);
    
    // 设置选中框大小与当前panel匹配
    lv_obj_set_size(selection_box, lv_area_get_width(&area), lv_area_get_height(&area));
    lv_obj_set_style_radius(selection_box, lv_obj_get_style_radius(app_buttons[current_app], LV_PART_MAIN), LV_PART_MAIN);
    
    // 创建X坐标移动动画
    if (current_x != area.x1) {
        lv_anim_t anim_x;
        lv_anim_init(&anim_x);
        lv_anim_set_var(&anim_x, selection_box);
        lv_anim_set_time(&anim_x, 300);  // 300ms动画时长
        lv_anim_set_path_cb(&anim_x, lv_anim_path_ease_out);
        lv_anim_set_values(&anim_x, current_x, area.x1);
        lv_anim_set_exec_cb(&anim_x, anim_cb_set_x);
        lv_anim_start(&anim_x);
    }
    
    // 创建Y坐标移动动画
    if (current_y != area.y1) {
        lv_anim_t anim_y;
        lv_anim_init(&anim_y);
        lv_anim_set_var(&anim_y, selection_box);
        lv_anim_set_time(&anim_y, 300);  // 300ms动画时长
        lv_anim_set_path_cb(&anim_y, lv_anim_path_ease_out);
        lv_anim_set_values(&anim_y, current_y, area.y1);
        lv_anim_set_exec_cb(&anim_y, anim_cb_set_y);
        lv_anim_start(&anim_y);
    }
}

// 处理应用切换请求
static void menu_process_app_switch(void) {
    if (!app_switch_requested) return;
    
    ESP_LOGI("KNOB_MENU", "Processing app switch to: %d", app_to_switch);
    
    // 先注销menu旋钮驱动
    lv_knob_menu_unregister();
    
    // 根据选中的应用进入对应的界面
    switch (app_to_switch) {
        case APP_MUSIC:
            // 音乐应用：创建音乐界面并切换
            lv_demo_music();
            lv_knob_music_register();
            lv_disp_load_scr(lv_demo_music_get_screen());
            break;
        case APP_CLOCK:
            // 时钟应用：先注册时钟旋钮，然后初始化UI，最后销毁菜单UI
            extern void ui_init(void);
            extern void menu_ui_destroy(void);
            
            lv_knob_clock_register();
            ui_init();
            menu_ui_destroy(); // 延迟销毁菜单UI
            break;
        case APP_WEATHER:
            // 天气应用：先注册时钟旋钮，然后初始化UI，最后销毁菜单UI
            extern void ui_weather_init(void);
            extern void menu_ui_destroy(void);
            
            lv_knob_clock_register();
            ui_weather_init();
            menu_ui_destroy(); // 延迟销毁菜单UI
            break;
        case APP_SETTINGS:
            // 设置应用：销毁menu并初始化setting界面
            extern void setting_ui_init(void);
            extern void menu_ui_destroy(void);
            
            // 销毁菜单UI
            menu_ui_destroy();
            // 初始化设置界面
            setting_ui_init();

            break;
        default:
            break;
    }
    
    // 重置切换请求标志
    app_switch_requested = false;
}

// 进入选中的应用
static void menu_app_enter_selected(void) {
    // 不直接执行应用切换，而是设置一个标志
    // 这样可以避免在输入事件处理函数中直接进行大量UI操作
    app_to_switch = current_app;
    app_switch_requested = true;
    
    ESP_LOGI("KNOB_MENU", "App switch requested to: %d", current_app);
}

// 注册应用切换定时器回调
static void menu_app_switch_timer_cb(lv_timer_t *timer) {
    menu_process_app_switch();
    (void)timer;
}

// menu driver
static knob_handle_t g_knob_menu = NULL;
static int32_t       g_menu_enc_diff = 0;   // 累计步数
static lv_indev_t   *g_knob_menu_indev = NULL;

static uint32_t last_menu_tick    = 0;
static bool     g_menu_btn_pressed = false;   
static uint32_t last_menu_btn_tick = 0; /* 简单消抖 */

// 应用切换定时器
static lv_timer_t *app_switch_timer = NULL;

// menu旋钮的输入设备读取函数
static void knob_menu_read(lv_indev_drv_t *drv, lv_indev_data_t *data)
{
    uint32_t now = lv_tick_get();
    if (g_menu_btn_pressed) {
        g_menu_btn_pressed = false;
        if (now - last_menu_btn_tick < 200) return;          /* 200 ms 消抖 */
        last_menu_btn_tick = now;
        
        // 按钮按下的处理 - 进入选中的应用
        ESP_LOGI("KNOB_MENU", "Menu Button pressed - entering app");
        menu_app_enter_selected();
        
        // 处理完按钮事件后立即返回，因为menu驱动可能已被注销
        // 此时继续执行后续代码可能会访问已释放的资源
        data->enc_diff = 0;
        data->state    = LV_INDEV_STATE_RELEASED;
        return;
    }
    (void)drv;
    if (g_menu_enc_diff == 0) return;

    if (now - last_menu_tick < 500) {   // 降低响应间隔，使菜单导航更流畅
        g_menu_enc_diff = 0;
        goto menu_skip;
    }
    last_menu_tick = now;

    // 旋钮旋转的处理 - 选择不同的应用
    if (g_menu_enc_diff > 0) {
        // 向右旋转 - 切换到下一个应用
        current_app = (current_app + 1) % APP_COUNT;
        ESP_LOGI("KNOB_MENU", "Menu encoder turned right - app: %d", current_app);
    } else {
        // 向左旋转 - 切换到上一个应用
        current_app = (current_app - 1 + APP_COUNT) % APP_COUNT;
        ESP_LOGI("KNOB_MENU", "Menu encoder turned left - app: %d", current_app);
    }
    
    // 更新选中应用的高亮显示
    menu_app_update_selection();

menu_skip:
    // 清理差值
    data->enc_diff = 0;
    data->state    = LV_INDEV_STATE_RELEASED;
    g_menu_enc_diff = 0;
}

// menu旋钮左旋回调
static void knob_menu_left_cb(void *k, void *u)
{
    g_menu_enc_diff = g_menu_enc_diff - 100;
    ESP_LOGI("KNOB_MENU", "← Menu Left  (diff=%ld)", g_menu_enc_diff);
    (void)k; (void)u;
}

// menu旋钮右旋回调
static void knob_menu_right_cb(void *k, void *u)
{
    g_menu_enc_diff++;
    ESP_LOGI("KNOB_MENU", "→ Menu Right (diff=%ld)", g_menu_enc_diff);
    (void)k; (void)u;
}

// menu旋钮按钮回调
static void knob_menu_button(void *k, void *u)
{
    g_menu_btn_pressed = true;
    ESP_LOGI("KNOB_MENU", "Menu Button pressed");
    (void)k; (void)u;
}

// 注册menu旋钮功能
void lv_knob_menu_register(void)
{
    /* 1. 创建双GPIO旋钮 */
    dual_knob_config_t cfg = { 
        .gpio_encoder_a = 7, 
        .gpio_encoder_a1 = 3,  // 假设A1使用GPIO 5
        .gpio_encoder_b = 0, 
        .gpio_encoder_b1 = 6,  // 假设B1使用GPIO 6
        .gpio_button = 18 
    };
    g_knob_menu = iot_dual_knob_create(&cfg);
    iot_knob_register_cb(g_knob_menu, KNOB_LEFT,  knob_menu_left_cb,  NULL);
    iot_knob_register_cb(g_knob_menu, KNOB_RIGHT, knob_menu_right_cb, NULL);
    iot_knob_register_cb(g_knob_menu, KNOB_BUTTON, knob_menu_button, NULL);

    /* 2. 注册为 LVGL ENCODER 设备 */
    static lv_indev_drv_t indev_drv_encoder_menu;
    lv_indev_drv_init(&indev_drv_encoder_menu);
    indev_drv_encoder_menu.type        = LV_INDEV_TYPE_ENCODER;
    indev_drv_encoder_menu.read_cb     = knob_menu_read;
    g_knob_menu_indev = lv_indev_drv_register(&indev_drv_encoder_menu);

    /* 3. 挂到默认组 */
    lv_indev_set_group(g_knob_menu_indev, lv_group_get_default());
    
    /* 4. 初始化应用按钮指针并设置初始选中状态 */
    menu_app_buttons_init();
    menu_app_update_selection();
    
    /* 5. 创建应用切换定时器 */
    if (app_switch_timer == NULL) {
        app_switch_timer = lv_timer_create(menu_app_switch_timer_cb, 500, NULL);
        lv_timer_set_repeat_count(app_switch_timer, -1); // 无限重复
    }
}

// setting driver
static knob_handle_t g_knob_setting = NULL;
static int32_t       g_setting_enc_diff = 0;   // 累计步数
static lv_indev_t   *g_knob_setting_indev = NULL;

static bool     g_setting_btn_pressed = false;   
static uint32_t last_setting_btn_tick = 0; /* 简单消抖 */
static bool setting_switch_requested = false; /* 设置界面切换请求标志 */

// 设置界面切换定时器回调
static void setting_switch_timer_cb(lv_timer_t *timer) {
    if (!setting_switch_requested) return;
    
    ESP_LOGI("KNOB_SETTING", "Processing setting to menu switch");
    
    // 先注销setting旋钮驱动
    lv_knob_setting_unregister();
    
    // 销毁设置界面并返回菜单
    extern void setting_ui_destroy(void);
    extern void menu_ui_init(void);
    extern void lv_knob_menu_register(void);
    
    // 执行界面切换
    setting_ui_destroy();
    menu_ui_init();
    lv_knob_menu_register();
    
    // 清除切换请求标志
    setting_switch_requested = false;
    
    (void)timer;
}

// setting旋钮的输入设备读取函数
static void knob_setting_read(lv_indev_drv_t *drv, lv_indev_data_t *data)
{
    uint32_t now = lv_tick_get();
    if (g_setting_btn_pressed) {
        g_setting_btn_pressed = false;
        if (now - last_setting_btn_tick < 200) return;          /* 200 ms 消抖 */
        last_setting_btn_tick = now;
        
        // 按钮按下的处理 - 返回menu
        ESP_LOGI("KNOB_SETTING", "Setting Button pressed - requesting return to menu");
        
        // 设置切换请求标志
        setting_switch_requested = true;
        
        // 创建一次性定时器来处理界面切换
        lv_timer_create(setting_switch_timer_cb, 10, NULL);
        
        // 处理完按钮事件后立即返回
        data->enc_diff = 0;
        data->state    = LV_INDEV_STATE_RELEASED;
        return;
    }
    (void)drv;
    
    // setting界面不需要处理旋钮旋转
    data->enc_diff = 0;
    data->state    = LV_INDEV_STATE_RELEASED;
    g_setting_enc_diff = 0;
}

// setting旋钮左旋回调
static void knob_setting_left_cb(void *k, void *u)
{
    g_setting_enc_diff--;
    ESP_LOGI("KNOB_SETTING", "← Setting Left  (diff=%ld)", g_setting_enc_diff);
    (void)k; (void)u;
}

// setting旋钮右旋回调
static void knob_setting_right_cb(void *k, void *u)
{
    g_setting_enc_diff++;
    ESP_LOGI("KNOB_SETTING", "→ Setting Right (diff=%ld)", g_setting_enc_diff);
    (void)k; (void)u;
}

// setting旋钮按钮回调
static void knob_setting_button(void *k, void *u)
{
    g_setting_btn_pressed = true;
    ESP_LOGI("KNOB_SETTING", "Setting Button pressed");
    (void)k; (void)u;
}

// 注册setting旋钮功能
void lv_knob_setting_register(void)
{
    /* 1. 创建双GPIO旋钮 */
    dual_knob_config_t cfg = { 
        .gpio_encoder_a = 6, 
        .gpio_encoder_a1 = 5,  // 假设A1使用GPIO 5
        .gpio_encoder_b = 0, 
        .gpio_encoder_b1 = 6,  // 假设B1使用GPIO 6
        .gpio_button = 18 
    };
    g_knob_setting = iot_dual_knob_create(&cfg);
    iot_knob_register_cb(g_knob_setting, KNOB_LEFT,  knob_setting_left_cb,  NULL);
    iot_knob_register_cb(g_knob_setting, KNOB_RIGHT, knob_setting_right_cb, NULL);
    iot_knob_register_cb(g_knob_setting, KNOB_BUTTON, knob_setting_button, NULL);

    /* 2. 注册为 LVGL ENCODER 设备 */
    static lv_indev_drv_t indev_drv_encoder_setting;
    lv_indev_drv_init(&indev_drv_encoder_setting);
    indev_drv_encoder_setting.type        = LV_INDEV_TYPE_ENCODER;
    indev_drv_encoder_setting.read_cb     = knob_setting_read;
    g_knob_setting_indev = lv_indev_drv_register(&indev_drv_encoder_setting);

    /* 3. 挂到默认组 */
    lv_indev_set_group(g_knob_setting_indev, lv_group_get_default());
}

// 注销setting旋钮功能
void lv_knob_setting_unregister(void)
{
    /* 1. 销毁LVGL输入设备 */
    if (g_knob_setting_indev) {
        lv_indev_delete(g_knob_setting_indev);
        g_knob_setting_indev = NULL;
    }
    
    /* 2. 删除旋钮实例 */
    if (g_knob_setting) {
        iot_knob_delete(g_knob_setting);
        g_knob_setting = NULL;
    }
    
    /* 3. 重置全局变量 */
    g_setting_enc_diff = 0;
    g_setting_btn_pressed = false;
}

// 注销menu旋钮功能
void lv_knob_menu_unregister(void)
{
    /* 1. 关闭应用切换定时器 */
    if (app_switch_timer) {
        lv_timer_del(app_switch_timer);
        app_switch_timer = NULL;
    }

    /* 2. 先取消所有回调函数，防止在删除过程中处理事件 */
    if (g_knob_menu) {
        iot_knob_unregister_cb(g_knob_menu, KNOB_LEFT);
        iot_knob_unregister_cb(g_knob_menu, KNOB_RIGHT);
        iot_knob_unregister_cb(g_knob_menu, KNOB_BUTTON);
    }

    /* 3. 从 LVGL 中移除输入设备 */
    if (g_knob_menu_indev) {
        // 使用lv_indev_delete_safe确保安全删除输入设备
        lv_indev_delete(g_knob_menu_indev); // 删除输入设备实例
        g_knob_menu_indev = NULL;
    }

    /* 4. 销毁底层 IoT 旋钮实例 */
    if (g_knob_menu) {
        iot_knob_delete(g_knob_menu);
        g_knob_menu = NULL;
    }

    /* 5. 清理其他资源 */
    g_menu_enc_diff = 0;
    g_menu_btn_pressed = false;
    last_menu_tick = 0;
    last_menu_btn_tick = 0;
    
    /* 6. 停止并删除选中框相关的动画 */
    if (selection_box) {
        lv_anim_del(selection_box, anim_cb_set_x);  // 删除X坐标动画
        lv_anim_del(selection_box, anim_cb_set_y);  // 删除Y坐标动画
        lv_obj_del(selection_box);
        selection_box = NULL;
    }
}

