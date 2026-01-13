/*
 * SPDX-FileCopyrightText: 2024-2025 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: CC0-1.0
 */

#pragma once

#include "esp_err.h"
#include "esp_spiffs.h"

/**
 * @brief SPIFFS configuration structure
 */
typedef struct {
    const char *base_path;   /*!< Mount point path */
    const char *partition_label; /*!< Partition label */
    size_t max_files;        /*!< Maximum number of open files */
    bool format_if_mount_failed; /*!< Format if mount failed */
} spiffs_config_t;

/**
 * @brief Default SPIFFS configuration
 */
#define SPIFFS_DEFAULT_CONFIG() { \
    .base_path = "/spiffs", \
    .partition_label = NULL, \
    .max_files = 5, \
    .format_if_mount_failed = true, \
}

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initialize SPIFFS file system
 *
 * @param config SPIFFS configuration (NULL to use default)
 * @return bool true on success, false on failure
 */
bool spiffs_init(const spiffs_config_t *config);

/**
 * @brief Deinitialize SPIFFS file system
 *
 * @return bool true on success, false on failure
 */
bool spiffs_deinit(void);

/**
 * @brief List all files in SPIFFS partition
 *
 * This function will list all files in the SPIFFS partition with their details.
 *
 * @return bool true on success, false on failure
 */
bool spiffs_list_files(void);

/**
 * @brief Play a music file from SPIFFS
 *
 * This function will play a music file from the SPIFFS partition.
 *
 * @param filename The name of the music file to play (including extension)
 * @return bool true on success, false on failure
 */
bool spiffs_play_music(const char *filename);

#ifdef __cplusplus
};
#endif
