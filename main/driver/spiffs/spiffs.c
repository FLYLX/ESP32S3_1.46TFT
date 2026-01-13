/*
 * SPDX-FileCopyrightText: 2024-2025 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: CC0-1.0
 */

#include "spiffs_driver.h"
#include "esp_log.h"
#include <sys/stat.h>
#include <dirent.h>
#include "PCM5101.h"

static const char *TAG = "spiffs";

bool spiffs_init(const spiffs_config_t *config)
{
    ESP_LOGI(TAG, "[SPIFFS INIT] Starting SPIFFS initialization process");
    
    // Step 1: Handle configuration
    ESP_LOGD(TAG, "[SPIFFS INIT] Step 1: Processing configuration");
    spiffs_config_t local_config = SPIFFS_DEFAULT_CONFIG();
    if (config != NULL) {
        ESP_LOGD(TAG, "[SPIFFS INIT] Using provided configuration");
        local_config = *config;
    } else {
        ESP_LOGD(TAG, "[SPIFFS INIT] Using default configuration");
    }
    
    ESP_LOGI(TAG, "[SPIFFS INIT] Configuration details:");
    ESP_LOGI(TAG, "[SPIFFS INIT]   - Base path: %s", local_config.base_path);
    ESP_LOGI(TAG, "[SPIFFS INIT]   - Partition label: %s", local_config.partition_label ? local_config.partition_label : "(default)");
    ESP_LOGI(TAG, "[SPIFFS INIT]   - Max files: %d", local_config.max_files);
    ESP_LOGI(TAG, "[SPIFFS INIT]   - Format if mount failed: %s", local_config.format_if_mount_failed ? "true" : "false");
    
    // Step 2: Prepare SPIFFS configuration structure
    ESP_LOGD(TAG, "[SPIFFS INIT] Step 2: Preparing ESP VFS SPIFFS configuration");
    esp_vfs_spiffs_conf_t spiffs_conf = {
        .base_path = local_config.base_path,
        .partition_label = local_config.partition_label,
        .max_files = local_config.max_files,
        .format_if_mount_failed = local_config.format_if_mount_failed
    };
    
    // Step 3: Register SPIFFS partition
    ESP_LOGD(TAG, "[SPIFFS INIT] Step 3: Registering SPIFFS partition");
    esp_err_t ret = esp_vfs_spiffs_register(&spiffs_conf);
    ESP_LOGD(TAG, "[SPIFFS INIT] esp_vfs_spiffs_register returned: %s", esp_err_to_name(ret));
    
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "[SPIFFS INIT] Step 3 FAILED: SPIFFS registration failed");
        if (ret == ESP_FAIL) {
            ESP_LOGE(TAG, "[SPIFFS INIT]   - Error: Failed to mount or format filesystem");
        } else if (ret == ESP_ERR_NOT_FOUND) {
            ESP_LOGE(TAG, "[SPIFFS INIT]   - Error: Failed to find SPIFFS partition");
        } else {
            ESP_LOGE(TAG, "[SPIFFS INIT]   - Error: %s", esp_err_to_name(ret));
        }
        return false;
    }
    ESP_LOGI(TAG, "[SPIFFS INIT] Step 4 SUCCESS: SPIFFS partition registered");
    
    // Step 5: Check partition information (optional, but useful for status)
    ESP_LOGD(TAG, "[SPIFFS INIT] Step 5: Retrieving SPIFFS partition information");
    size_t total = 0, used = 0;
    ret = esp_spiffs_info(local_config.partition_label, &total, &used);
    if (ret == ESP_OK) {
        ESP_LOGI(TAG, "[SPIFFS INIT] Step 5 SUCCESS: Partition information retrieved");
        ESP_LOGI(TAG, "[SPIFFS INIT] Partition details:");
        ESP_LOGI(TAG, "[SPIFFS INIT]   - Total size: %zu bytes", total);
        ESP_LOGI(TAG, "[SPIFFS INIT]   - Used space: %zu bytes", used);
        ESP_LOGI(TAG, "[SPIFFS INIT]   - Free space: %zu bytes", total - used);
        ESP_LOGI(TAG, "[SPIFFS INIT]   - Usage percentage: %.1f%%", (float)used / (float)total * 100.0f);
    } else {
        ESP_LOGW(TAG, "[SPIFFS INIT] Warning: Failed to get partition information (%s)", esp_err_to_name(ret));
        // Continue anyway, since SPIFFS is already registered
    }
    
    ESP_LOGI(TAG, "[SPIFFS INIT] SPIFFS initialization completed successfully!");
    return true;
}

bool spiffs_deinit(void) {
    ESP_LOGI(TAG, "[SPIFFS DEINIT] Starting SPIFFS deinitialization process");
    
    // Step 1: Get default configuration to retrieve partition label
    ESP_LOGD(TAG, "[SPIFFS DEINIT] Step 1: Retrieving default configuration");
    spiffs_config_t default_config = SPIFFS_DEFAULT_CONFIG();
    ESP_LOGD(TAG, "[SPIFFS DEINIT] Using partition label: %s", default_config.partition_label ? default_config.partition_label : "(default)");
    
    // Step 2: Unregister SPIFFS partition
    ESP_LOGD(TAG, "[SPIFFS DEINIT] Step 2: Unregistering SPIFFS partition");
    esp_err_t ret = esp_vfs_spiffs_unregister(default_config.partition_label);
    ESP_LOGD(TAG, "[SPIFFS DEINIT] esp_vfs_spiffs_unregister returned: %s", esp_err_to_name(ret));
    
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "[SPIFFS DEINIT] Step 2 FAILED: Failed to unregister SPIFFS");
        ESP_LOGE(TAG, "[SPIFFS DEINIT]   - Error: %s", esp_err_to_name(ret));
        return false;
    }
    
    ESP_LOGI(TAG, "[SPIFFS DEINIT] Step 2 SUCCESS: SPIFFS partition unregistered");
    ESP_LOGI(TAG, "[SPIFFS DEINIT] SPIFFS deinitialization completed successfully!");
    return true;
}

bool spiffs_list_files(void) {
    ESP_LOGI(TAG, "[SPIFFS LIST] Listing files in SPIFFS partition");
    
    // Get default configuration to retrieve base path
    spiffs_config_t default_config = SPIFFS_DEFAULT_CONFIG();
    const char *base_path = default_config.base_path;
    
    ESP_LOGI(TAG, "[SPIFFS LIST] Base path: %s", base_path);
    
    // Open directory
    DIR *dir = opendir(base_path);
    if (dir == NULL) {
        ESP_LOGE(TAG, "[SPIFFS LIST] Failed to open directory %s", base_path);
        return false;
    }
    
    struct dirent *entry;
    int file_count = 0;
    
    ESP_LOGI(TAG, "[SPIFFS LIST] Found files:");
    ESP_LOGI(TAG, "[SPIFFS LIST] %-20s %10s", "Filename", "Size (bytes)");
    ESP_LOGI(TAG, "[SPIFFS LIST] %s", "------------------------------------");
    
    // Read all entries
    while ((entry = readdir(dir)) != NULL) {
        // Skip '.' and '..' entries
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
            continue;
        }
        
        // Create full path
        char full_path[512];
        snprintf(full_path, sizeof(full_path), "%s/%s", base_path, entry->d_name);
        
        // Get file information
        struct stat stat_buf;
        if (stat(full_path, &stat_buf) == 0) {
            // Print file details
            ESP_LOGI(TAG, "[SPIFFS LIST] %-20s %10zu", entry->d_name, stat_buf.st_size);
            file_count++;
        } else {
            ESP_LOGE(TAG, "[SPIFFS LIST] Failed to get info for file %s", entry->d_name);
        }
    }
    
    // Close directory
    closedir(dir);
    
    if (file_count == 0) {
        ESP_LOGI(TAG, "[SPIFFS LIST] No files found in SPIFFS partition");
    } else {
        ESP_LOGI(TAG, "[SPIFFS LIST] Total files: %d", file_count);
    }
    
    ESP_LOGI(TAG, "[SPIFFS LIST] File listing completed");
    return true;
}

bool spiffs_play_music(const char *filename) {
    if (filename == NULL) {
        ESP_LOGE(TAG, "[SPIFFS PLAY] Invalid filename: NULL");
        return false;
    }
    
    ESP_LOGI(TAG, "[SPIFFS PLAY] Attempting to play music file: %s", filename);
    
    // Get default configuration to retrieve base path
    spiffs_config_t default_config = SPIFFS_DEFAULT_CONFIG();
    const char *base_path = default_config.base_path;
    
    ESP_LOGI(TAG, "[SPIFFS PLAY] Base path: %s", base_path);
    
    // Check if Audio_Init has been called
    // Note: We assume Audio_Init is called elsewhere in the application
    
    // Call Play_Music function from Audio_Driver
    Play_Music(base_path, filename);
    
    ESP_LOGI(TAG, "[SPIFFS PLAY] Music playback started for file: %s", filename);
    return true;
}
