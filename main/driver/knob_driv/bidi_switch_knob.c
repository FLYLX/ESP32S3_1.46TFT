/*
 * SPDX-FileCopyrightText: 2016-2024 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 *
 *
 * Modified by planevina 2025-01-20
 */

#include <stdio.h>
#include "driver/gpio.h"
#include "esp_attr.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "bidi_switch_knob.h"

static const char *TAG = "Knob";

#define TICKS_INTERVAL 2
#define DEBOUNCE_TICKS 2

#define KNOB_CHECK(a, str, ret_val)                               \
    if (!(a))                                                     \
    {                                                             \
        ESP_LOGE(TAG, "%s(%d): %s", __FUNCTION__, __LINE__, str); \
        return (ret_val);                                         \
    }

#define KNOB_CHECK_GOTO(a, str, label)                                         \
    if (!(a))                                                                  \
    {                                                                          \
        ESP_LOGE(TAG, "%s:%d (%s):%s", __FILE__, __LINE__, __FUNCTION__, str); \
        goto label;                                                            \
    }

#define CALL_EVENT_CB(ev) \
    if (knob->cb[ev])     \
    knob->cb[ev](knob, knob->usr_data[ev])

typedef struct Knob
{
    bool is_dual_knob;                             /*<! true means dual GPIO knob (A/A1, B/B1) */
    bool encoder_a_change;                          /*<! true means Encoder A phase Inverted*/
    bool encoder_b_change;                          /*<! true means Encoder B phase Inverted*/
    uint8_t debounce_a_cnt;                         /*!< Encoder A phase debounce count */
    uint8_t debounce_b_cnt;                         /*!< Encoder B phase debounce count */
    uint8_t debounce_a1_cnt;                        /*!< Encoder A1 phase debounce count */
    uint8_t debounce_b1_cnt;                        /*!< Encoder B1 phase debounce count */
    uint8_t encoder_a_level;                        /*!< Encoder A phase current level */
    uint8_t encoder_b_level;                        /*!< Encoder B phase current Level */
    uint8_t encoder_a1_level;                       /*!< Encoder A1 phase current level */
    uint8_t encoder_b1_level;                       /*!< Encoder B1 phase current Level */
    knob_event_t event;                             /*!< Current event */
    int count_value;                                /*!< Knob count */
    uint8_t (*hal_knob_level)(void *hardware_data); /*!< Get current level */
    void *encoder_a;                                /*!< Encoder A phase gpio number */
    void *encoder_b;                                /*!< Encoder B phase gpio number */
    void *encoder_a1;                               /*!< Encoder A1 phase gpio number */
    void *encoder_b1;                               /*!< Encoder B1 phase gpio number */
    void *usr_data[KNOB_EVENT_MAX];                 /*!< User data for event */
    knob_cb_t cb[KNOB_EVENT_MAX];                   /*!< Event callback */
    struct Knob *next;                              /*!< Next pointer */
    void *button;               /*!< Button gpio number */
    uint8_t button_level;       /*!< current level */
    uint8_t debounce_btn_cnt;   /*!< debounce counter */
    bool    btn_prev_stable;    /*!< last stable state (for edge) */
} knob_dev_t;

static knob_dev_t *s_head_handle = NULL;
static esp_timer_handle_t s_knob_timer_handle;
static bool s_is_timer_running = false;

// 检查GPIO是否已经被其他实例使用
static bool is_gpio_in_use(uint32_t gpio_num)
{
    knob_dev_t *target = s_head_handle;
    while (target)
    {
        uint32_t curr_encoder_a = (uint32_t)(long)target->encoder_a;
        uint32_t curr_encoder_b = (uint32_t)(long)target->encoder_b;
        uint32_t curr_encoder_a1 = (uint32_t)(long)target->encoder_a1;
        uint32_t curr_encoder_b1 = (uint32_t)(long)target->encoder_b1;
        uint32_t curr_button = (uint32_t)(long)target->button;
        
        if (curr_encoder_a == gpio_num || curr_encoder_b == gpio_num || 
            curr_encoder_a1 == gpio_num || curr_encoder_b1 == gpio_num || curr_button == gpio_num)
            return true;
        
        target = target->next;
    }
    return false;
}

// 判定函数
static void process_knob_channel(uint8_t current_level, uint8_t *prev_level,
                                 uint8_t *debounce_cnt, int *count_value,
                                 knob_event_t event, bool is_increment, knob_dev_t *knob)
{
    if (current_level == 0)
    {
        if (current_level != *prev_level)
            *debounce_cnt = 0;
        else
            (*debounce_cnt)++;
    }
    else
    {
        if (current_level != *prev_level && ++(*debounce_cnt) >= DEBOUNCE_TICKS)
        {
            *debounce_cnt = 0;
            *count_value += is_increment ? 1 : -1;
            knob->event = event;
            CALL_EVENT_CB(event);
        }
        else
            *debounce_cnt = 0;
    }
    *prev_level = current_level;
}

static void knob_handler(knob_dev_t *knob)
{
    if (knob->is_dual_knob) {
        // 双GPIO模式：A和A1同时触发为右转，B和B1同时触发为左转
        uint8_t pha_value = knob->hal_knob_level(knob->encoder_a);
        uint8_t pha1_value = knob->hal_knob_level(knob->encoder_a1);
        uint8_t phb_value = knob->hal_knob_level(knob->encoder_b);
        uint8_t phb1_value = knob->hal_knob_level(knob->encoder_b1);
        
        // 处理A和A1同时触发的右转逻辑
        if (pha_value == 0 && pha1_value == 0) {
            if (pha_value != knob->encoder_a_level || pha1_value != knob->encoder_a1_level)
                knob->debounce_a_cnt = 0;
            else
                knob->debounce_a_cnt++;
        } else {
            if ((pha_value != knob->encoder_a_level || pha1_value != knob->encoder_a1_level) && 
                ++knob->debounce_a_cnt >= DEBOUNCE_TICKS) {
                knob->debounce_a_cnt = 0;
                knob->count_value++;
                knob->event = KNOB_RIGHT;
                CALL_EVENT_CB(KNOB_RIGHT);
            } else {
                knob->debounce_a_cnt = 0;
            }
        }
        
        // 处理B和B1同时触发的左转逻辑
        if (phb_value == 0 && phb1_value == 0) {
            if (phb_value != knob->encoder_b_level || phb1_value != knob->encoder_b1_level)
                knob->debounce_b_cnt = 0;
            else
                knob->debounce_b_cnt++;
        } else {
            if ((phb_value != knob->encoder_b_level || phb1_value != knob->encoder_b1_level) && 
                ++knob->debounce_b_cnt >= DEBOUNCE_TICKS) {
                knob->debounce_b_cnt = 0;
                knob->count_value--;
                knob->event = KNOB_LEFT;
                CALL_EVENT_CB(KNOB_LEFT);
            } else {
                knob->debounce_b_cnt = 0;
            }
        }
        
        // 更新电平状态
        knob->encoder_a_level = pha_value;
        knob->encoder_a1_level = pha1_value;
        knob->encoder_b_level = phb_value;
        knob->encoder_b1_level = phb1_value;
    } else {
        // 原始单GPIO模式
        uint8_t pha_value = knob->hal_knob_level(knob->encoder_a);
        uint8_t phb_value = knob->hal_knob_level(knob->encoder_b);

        process_knob_channel(pha_value, &knob->encoder_a_level,
                             &knob->debounce_a_cnt, &knob->count_value,
                             KNOB_RIGHT, true, knob);

        process_knob_channel(phb_value, &knob->encoder_b_level,
                             &knob->debounce_b_cnt, &knob->count_value,
                             KNOB_LEFT, false, knob);
    }
    
    // 按钮处理（两种模式通用）
    uint8_t btn_now = knob->hal_knob_level(knob->button);

    if (btn_now == knob->btn_prev_stable) {          /* 稳定状态 */
        knob->debounce_btn_cnt = 0;
    } else {                                         /* 状态在抖动 */
        if (++knob->debounce_btn_cnt >= DEBOUNCE_TICKS) {
            knob->btn_prev_stable = btn_now;
            knob->debounce_btn_cnt = 0;

            /* 只检测 **松→按** 的下降沿（上拉，按下为 0） */
            if (btn_now == 0) {
                knob->event = KNOB_BUTTON;
                CALL_EVENT_CB(KNOB_BUTTON);
            }
        }
    }
}

// 这是timer的回调函数，定期执行
static void knob_cb(void *args)
{
    knob_dev_t *target;
    for (target = s_head_handle; target; target = target->next)
    {
        knob_handler(target);
    }
}

knob_handle_t iot_dual_knob_create(const dual_knob_config_t *config)
{
    KNOB_CHECK(NULL != config, "config pointer can't be NULL!", NULL)
    KNOB_CHECK(config->gpio_encoder_a != config->gpio_encoder_b, "encoder A can't be the same as encoder B", NULL);
    KNOB_CHECK(config->gpio_encoder_a1 != config->gpio_encoder_b1, "encoder A1 can't be the same as encoder B1", NULL);

    knob_dev_t *knob = (knob_dev_t *)calloc(1, sizeof(knob_dev_t));
    KNOB_CHECK(NULL != knob, "alloc knob failed", NULL);

    esp_err_t ret = ESP_OK;
    // 只有当GPIO未被其他实例使用时，才初始化
    if (!is_gpio_in_use(config->gpio_encoder_a))
    {
        ret = knob_gpio_init(config->gpio_encoder_a);
        KNOB_CHECK(ESP_OK == ret, "encoder A gpio init failed", NULL);
    }
    if (!is_gpio_in_use(config->gpio_encoder_a1))
    {
        ret = knob_gpio_init(config->gpio_encoder_a1);
        KNOB_CHECK_GOTO(ESP_OK == ret, "encoder A1 gpio init failed", _encoder_deinit);
    }
    if (!is_gpio_in_use(config->gpio_encoder_b))
    {
        ret = knob_gpio_init(config->gpio_encoder_b);
        KNOB_CHECK_GOTO(ESP_OK == ret, "encoder B gpio init failed", _encoder_deinit);
    }
    if (!is_gpio_in_use(config->gpio_encoder_b1))
    {
        ret = knob_gpio_init(config->gpio_encoder_b1);
        KNOB_CHECK_GOTO(ESP_OK == ret, "encoder B1 gpio init failed", _encoder_deinit);
    }
    if (!is_gpio_in_use(config->gpio_button))
    {
        ret = knob_gpio_init(config->gpio_button);
        KNOB_CHECK_GOTO(ESP_OK == ret, "button gpio init failed", _encoder_deinit);
    }

    /* 2. 记录按钮 gpio 号 */
    knob->button = (void *)(long)config->gpio_button;
    knob->button_level = knob_gpio_get_key_level(knob->button);
    knob->debounce_btn_cnt = 0;
    knob->btn_prev_stable  = knob->button_level;
    knob->hal_knob_level = knob_gpio_get_key_level;
    
    // 设置双GPIO标志
    knob->is_dual_knob = true;
    
    // 记录GPIO号
    knob->encoder_a = (void *)(long)config->gpio_encoder_a;
    knob->encoder_a1 = (void *)(long)config->gpio_encoder_a1;
    knob->encoder_b = (void *)(long)config->gpio_encoder_b;
    knob->encoder_b1 = (void *)(long)config->gpio_encoder_b1;

    // 初始化电平状态
    knob->encoder_a_level = knob->hal_knob_level(knob->encoder_a);
    knob->encoder_a1_level = knob->hal_knob_level(knob->encoder_a1);
    knob->encoder_b_level = knob->hal_knob_level(knob->encoder_b);
    knob->encoder_b1_level = knob->hal_knob_level(knob->encoder_b1);

    knob->event = KNOB_NONE;

    knob->next = s_head_handle;
    s_head_handle = knob;

    if (!s_knob_timer_handle)
    {
        esp_timer_create_args_t knob_timer = {0};
        knob_timer.arg = NULL;
        knob_timer.callback = knob_cb;
        knob_timer.dispatch_method = ESP_TIMER_TASK;
        knob_timer.name = "knob_timer";
        esp_timer_create(&knob_timer, &s_knob_timer_handle);
    }

    if (!s_is_timer_running)
    {
        esp_timer_start_periodic(s_knob_timer_handle, TICKS_INTERVAL * 1000U);
        s_is_timer_running = true;
    }

    ESP_LOGI(TAG, "Iot Dual Knob Config Succeed, encoder A:%d, A1:%d, encoder B:%d, B1:%d", 
             config->gpio_encoder_a, config->gpio_encoder_a1, config->gpio_encoder_b, config->gpio_encoder_b1);
    return (knob_handle_t)knob;

_encoder_deinit:
    knob_gpio_deinit(config->gpio_encoder_b1);
    knob_gpio_deinit(config->gpio_encoder_b);
    knob_gpio_deinit(config->gpio_encoder_a1);
    knob_gpio_deinit(config->gpio_encoder_a);
    return NULL;
}

knob_handle_t iot_knob_create(const knob_config_t *config)
{
    KNOB_CHECK(NULL != config, "config pointer can't be NULL!", NULL)
    KNOB_CHECK(config->gpio_encoder_a != config->gpio_encoder_b, "encoder A can't be the same as encoder B", NULL);

    knob_dev_t *knob = (knob_dev_t *)calloc(1, sizeof(knob_dev_t));
    KNOB_CHECK(NULL != knob, "alloc knob failed", NULL);

    esp_err_t ret = ESP_OK;
    // 只有当GPIO未被其他实例使用时，才初始化
    if (!is_gpio_in_use(config->gpio_encoder_a))
    {
        ret = knob_gpio_init(config->gpio_encoder_a);
        KNOB_CHECK(ESP_OK == ret, "encoder A gpio init failed", NULL);
    }
    if (!is_gpio_in_use(config->gpio_encoder_b))
    {
        ret = knob_gpio_init(config->gpio_encoder_b);
        KNOB_CHECK_GOTO(ESP_OK == ret, "encoder B gpio init failed", _encoder_deinit);
    }
    if (!is_gpio_in_use(config->gpio_button))
    {
        ret = knob_gpio_init(config->gpio_button);
        KNOB_CHECK_GOTO(ESP_OK == ret, "button gpio init failed", _encoder_deinit);
    }

    /* 2. 记录按钮 gpio 号 */
    knob->button = (void *)(long)config->gpio_button;
    knob->button_level = knob_gpio_get_key_level(knob->button);
    knob->debounce_btn_cnt = 0;
    knob->btn_prev_stable  = knob->button_level;
    knob->hal_knob_level = knob_gpio_get_key_level;
    knob->encoder_a = (void *)(long)config->gpio_encoder_a;
    knob->encoder_b = (void *)(long)config->gpio_encoder_b;

    knob->encoder_a_level = knob->hal_knob_level(knob->encoder_a);
    knob->encoder_b_level = knob->hal_knob_level(knob->encoder_b);

    knob->event = KNOB_NONE;

    knob->next = s_head_handle;
    s_head_handle = knob;

    if (!s_knob_timer_handle)
    {
        esp_timer_create_args_t knob_timer = {0};
        knob_timer.arg = NULL;
        knob_timer.callback = knob_cb;
        knob_timer.dispatch_method = ESP_TIMER_TASK;
        knob_timer.name = "knob_timer";
        esp_timer_create(&knob_timer, &s_knob_timer_handle);
    }

    if (!s_is_timer_running)
    {
        esp_timer_start_periodic(s_knob_timer_handle, TICKS_INTERVAL * 1000U);
        s_is_timer_running = true;
    }

    ESP_LOGI(TAG, "Iot Knob Config Succeed, encoder A:%d, encoder B:%d", config->gpio_encoder_a, config->gpio_encoder_b);
    return (knob_handle_t)knob;

_encoder_deinit:
    knob_gpio_deinit(config->gpio_encoder_b);
    knob_gpio_deinit(config->gpio_encoder_a);
    return NULL;
}

esp_err_t iot_knob_delete(knob_handle_t knob_handle)
{
    esp_err_t ret = ESP_OK;
    KNOB_CHECK(NULL != knob_handle, "Pointer of handle is invalid", ESP_ERR_INVALID_ARG);
    knob_dev_t *knob = (knob_dev_t *)knob_handle;
    
    // 保存当前实例使用的GPIO引脚
    uint32_t encoder_a_gpio = (uint32_t)(long)knob->encoder_a;
    uint32_t encoder_b_gpio = (uint32_t)(long)knob->encoder_b;
    uint32_t encoder_a1_gpio = 0;
    uint32_t encoder_b1_gpio = 0;
    uint32_t button_gpio = (uint32_t)(long)knob->button;
    
    // 如果是双GPIO模式，保存A1和B1的GPIO
    if (knob->is_dual_knob) {
        encoder_a1_gpio = (uint32_t)(long)knob->encoder_a1;
        encoder_b1_gpio = (uint32_t)(long)knob->encoder_b1;
    }
    
    // 从链表中删除当前实例
    knob_dev_t **curr;
    for (curr = &s_head_handle; *curr;)
    {
        knob_dev_t *entry = *curr;
        if (entry == knob)
        {
            *curr = entry->next;
            free(entry);
            break; // 只删除指定的实例
        }
        else
        {
            curr = &entry->next;
        }
    }

    // 检查是否还有其他实例使用相同的GPIO引脚
    bool encoder_a_in_use = false;
    bool encoder_b_in_use = false;
    bool encoder_a1_in_use = false;
    bool encoder_b1_in_use = false;
    bool button_in_use = false;
    
    knob_dev_t *target = s_head_handle;
    while (target)
    {
        uint32_t curr_encoder_a = (uint32_t)(long)target->encoder_a;
        uint32_t curr_encoder_b = (uint32_t)(long)target->encoder_b;
        uint32_t curr_encoder_a1 = (uint32_t)(long)target->encoder_a1;
        uint32_t curr_encoder_b1 = (uint32_t)(long)target->encoder_b1;
        uint32_t curr_button = (uint32_t)(long)target->button;
        
        if (curr_encoder_a == encoder_a_gpio)
            encoder_a_in_use = true;
        if (curr_encoder_b == encoder_b_gpio)
            encoder_b_in_use = true;
        if (curr_encoder_a1 == encoder_a1_gpio)
            encoder_a1_in_use = true;
        if (curr_encoder_b1 == encoder_b1_gpio)
            encoder_b1_in_use = true;
        if (curr_button == button_gpio)
            button_in_use = true;
        
        target = target->next;
    }
    
    // 只有当没有其他实例使用相同引脚时，才释放GPIO资源
    if (!encoder_a_in_use)
    {
        ret = knob_gpio_deinit(encoder_a_gpio);
        KNOB_CHECK(ESP_OK == ret, "encoder A gpio deinit failed", ESP_FAIL);
    }
    if (!encoder_b_in_use)
    {
        ret = knob_gpio_deinit(encoder_b_gpio);
        KNOB_CHECK(ESP_OK == ret, "encoder B gpio deinit failed", ESP_FAIL);
    }
    if (knob->is_dual_knob) {
        if (!encoder_a1_in_use)
        {
            ret = knob_gpio_deinit(encoder_a1_gpio);
            KNOB_CHECK(ESP_OK == ret, "encoder A1 gpio deinit failed", ESP_FAIL);
        }
        if (!encoder_b1_in_use)
        {
            ret = knob_gpio_deinit(encoder_b1_gpio);
            KNOB_CHECK(ESP_OK == ret, "encoder B1 gpio deinit failed", ESP_FAIL);
        }
    }
    if (!button_in_use)
    {
        ret = knob_gpio_deinit(button_gpio);
        KNOB_CHECK(ESP_OK == ret, "button gpio deinit failed", ESP_FAIL);
    }
    
    // 检查剩余实例数量
    uint16_t number = 0;
    target = s_head_handle;
    while (target)
    {
        target = target->next;
        number++;
    }
    ESP_LOGD(TAG, "remain knob number=%d", number);

    // 如果没有剩余实例，停止并删除定时器
    if (0 == number && s_is_timer_running)
    {
        esp_timer_stop(s_knob_timer_handle);
        esp_timer_delete(s_knob_timer_handle);
        s_is_timer_running = false;
        s_knob_timer_handle = NULL; // 确保句柄被正确重置
    }

    return ESP_OK;
}

esp_err_t iot_knob_register_cb(knob_handle_t knob_handle, knob_event_t event, knob_cb_t cb, void *usr_data)
{
    KNOB_CHECK(NULL != knob_handle, "Pointer of handle is invalid", ESP_ERR_INVALID_ARG);
    KNOB_CHECK(event < KNOB_EVENT_MAX, "event is invalid", ESP_ERR_INVALID_ARG);
    knob_dev_t *knob = (knob_dev_t *)knob_handle;
    knob->cb[event] = cb;
    knob->usr_data[event] = usr_data;
    return ESP_OK;
}

esp_err_t iot_knob_unregister_cb(knob_handle_t knob_handle, knob_event_t event)
{
    KNOB_CHECK(NULL != knob_handle, "Pointer of handle is invalid", ESP_ERR_INVALID_ARG);
    KNOB_CHECK(event < KNOB_EVENT_MAX, "event is invalid", ESP_ERR_INVALID_ARG);
    knob_dev_t *knob = (knob_dev_t *)knob_handle;
    knob->cb[event] = NULL;
    knob->usr_data[event] = NULL;
    return ESP_OK;
}

knob_event_t iot_knob_get_event(knob_handle_t knob_handle)
{
    KNOB_CHECK(NULL != knob_handle, "Pointer of handle is invalid", ESP_ERR_INVALID_ARG);
    knob_dev_t *knob = (knob_dev_t *)knob_handle;
    return knob->event;
}

int iot_knob_get_count_value(knob_handle_t knob_handle)
{
    KNOB_CHECK(NULL != knob_handle, "Pointer of handle is invalid", ESP_ERR_INVALID_ARG);
    knob_dev_t *knob = (knob_dev_t *)knob_handle;
    return knob->count_value;
}

esp_err_t iot_knob_clear_count_value(knob_handle_t knob_handle)
{
    KNOB_CHECK(NULL != knob_handle, "Pointer of handle is invalid", ESP_ERR_INVALID_ARG);
    knob_dev_t *knob = (knob_dev_t *)knob_handle;
    knob->count_value = 0;
    return ESP_OK;
}

esp_err_t iot_knob_resume(void)
{
    KNOB_CHECK(s_knob_timer_handle, "knob timer handle is invalid", ESP_ERR_INVALID_STATE);
    KNOB_CHECK(!s_is_timer_running, "knob timer is already running", ESP_ERR_INVALID_STATE);

    esp_err_t err = esp_timer_start_periodic(s_knob_timer_handle, TICKS_INTERVAL * 1000U);
    KNOB_CHECK(ESP_OK == err, "knob timer start failed", ESP_FAIL);
    s_is_timer_running = true;
    return ESP_OK;
}

esp_err_t iot_knob_stop(void)
{
    KNOB_CHECK(s_knob_timer_handle, "knob timer handle is invalid", ESP_ERR_INVALID_STATE);
    KNOB_CHECK(s_is_timer_running, "knob timer is not running", ESP_ERR_INVALID_STATE);

    esp_err_t err = esp_timer_stop(s_knob_timer_handle);
    KNOB_CHECK(ESP_OK == err, "knob timer stop failed", ESP_FAIL);
    s_is_timer_running = false;
    return ESP_OK;
}

esp_err_t knob_gpio_init(uint32_t gpio_num)
{
    gpio_config_t gpio_cfg = {
        .pin_bit_mask = (1ULL << gpio_num),
        .mode = GPIO_MODE_INPUT,
        .intr_type = GPIO_INTR_DISABLE,
        .pull_up_en = 1,
    };
    esp_err_t ret = gpio_config(&gpio_cfg);

    return ret;
}

esp_err_t knob_gpio_deinit(uint32_t gpio_num)
{
    return gpio_reset_pin(gpio_num);
}

uint8_t knob_gpio_get_key_level(void *gpio_num)
{
    return (uint8_t)gpio_get_level((uint32_t)gpio_num);
}
