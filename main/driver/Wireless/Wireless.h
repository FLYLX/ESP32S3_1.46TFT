#pragma once

#ifdef __cplusplus
extern "C" {
#endif

/* -------------- 下面是你原来的内容 -------------- */
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "esp_wifi.h"
#include "nvs_flash.h"
#include "esp_system.h"
#include "esp_bt.h"
#include "esp_gap_ble_api.h"
#include "esp_bt_main.h"
#include <stdio.h>
#include <string.h>

extern uint16_t BLE_NUM;
extern uint16_t WIFI_NUM;
extern bool Scan_finish;

void Wireless_Init(void);
void WIFI_Init(void *arg);
uint16_t WIFI_Scan(void);
void BLE_Init(void *arg);
uint16_t BLE_Scan(void);

wifi_ap_record_t * get_wifi_aps(uint16_t * count);
/* ---------------------------------------------- */

#ifdef __cplusplus
}
#endif