/**
 * @file app_nvs.c
 * @author Daniel Albu (albud456@gmail.com)
 * @brief 
 * @version 0.1
 * @date 2025-12-09
 * 
 * @copyright Copyright (c) 2025
 * 
 */

#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h> 
#include <esp_log.h>
#include <nvs_flash.h>

#include <wifi_app.h>
#include "app_nvs.h"


static const char *TAG = "app_nvs";

#define NVS_KEY_SSID     "ssid"
#define NVS_KEY_PASSWORD "password"
static const char *const sta_cred_keys[] = { NVS_KEY_SSID, NVS_KEY_PASSWORD };
const char app_nvs_sta_creds_namespace[] = "stacreds";

_Static_assert(MAXIMUM_SSID_LENGTH == sizeof(((wifi_config_t *)0)->sta.ssid),
               "SSID length constant must match wifi_config_t");
_Static_assert(MAXIMUM_PASSWORD_LENGTH == sizeof(((wifi_config_t *)0)->sta.password),
               "password length constant must match wifi_config_t");

esp_err_t app_nvs_save_sta_creds(void)
{
    ESP_LOGI(TAG, "app_nvs_save_sta_credentials: Saving STA creds to Flash");
    nvs_handle handle;
    esp_err_t esp_err;
    char ssid[MAXIMUM_SSID_LENGTH + 1] = {0};
    char password[MAXIMUM_PASSWORD_LENGTH + 1] = {0};

    // Get stored STA SSID
    esp_err = wifi_app_get_sta_ssid(ssid, sizeof(ssid));
    if (esp_err != ESP_OK) {
        ESP_LOGE(TAG, "failed to get STA SSID: %s", esp_err_to_name(esp_err));
        return esp_err;
    }

    // Get stored STA Password
    esp_err = wifi_app_get_sta_password(password, sizeof(password));
    if (esp_err != ESP_OK) {
        ESP_LOGE(TAG, "failed to get STA password: %s", esp_err_to_name(esp_err));
        return esp_err;
    }
    
    // Open NVS handler
    esp_err = nvs_open(app_nvs_sta_creds_namespace, NVS_READWRITE, &handle);
    if(esp_err != ESP_OK)
    {
        ESP_LOGE(TAG, "error opening nvs handle: %s", esp_err_to_name(esp_err));
        return esp_err;
    }
    esp_err = nvs_set_blob(handle, NVS_KEY_SSID, ssid, MAXIMUM_SSID_LENGTH);
    if(esp_err == ESP_OK)
    {
        esp_err = nvs_set_blob(handle, NVS_KEY_PASSWORD, password, MAXIMUM_PASSWORD_LENGTH);
    }
    if(esp_err == ESP_OK)
    {
        //commit credentials to nvs
        esp_err = nvs_commit(handle);
    }
    nvs_close(handle);    

    if(esp_err != ESP_OK)
    {
        ESP_LOGE(TAG, "saving credentials failed: %s", esp_err_to_name(esp_err));
    }
    else
    {
        ESP_LOGI(TAG, "saved credentials for SSID '%.32s'", ssid);
    }

    return esp_err;
}

bool app_nvs_load_sta_creds(void)
{
    ESP_LOGI(TAG, "app_nvs_load_sta_creds: loading sta creds from flash");
    
    nvs_handle handle;
    esp_err_t esp_err;
    char ssid[MAXIMUM_SSID_LENGTH + 1] = {0};
    char pass[MAXIMUM_PASSWORD_LENGTH + 1] = {0};
    size_t ssid_len = MAXIMUM_SSID_LENGTH;
    size_t pass_len = MAXIMUM_PASSWORD_LENGTH;

    esp_err = nvs_open(app_nvs_sta_creds_namespace, NVS_READONLY, &handle);
    if (esp_err != ESP_OK) {
        ESP_LOGI(TAG, "no saved credentials");
        return false;
    }

    esp_err = nvs_get_blob(handle, NVS_KEY_SSID, ssid, &ssid_len);
    if (esp_err != ESP_OK) {
        ESP_LOGW(TAG, "app_nvs_load_sta_creds: %s no station SSID found in NVS", esp_err_to_name(esp_err));
        nvs_close(handle);
        return false;
    }

    esp_err = nvs_get_blob(handle, NVS_KEY_PASSWORD, pass, &pass_len);
    nvs_close(handle);
    if (esp_err != ESP_OK) {
        ESP_LOGW(TAG, "app_nvs_load_sta_creds: %s no station password found in NVS", esp_err_to_name(esp_err));
        return false;
    }
    // append null terminator
    ssid[MAXIMUM_SSID_LENGTH] = '\0';
    pass[MAXIMUM_PASSWORD_LENGTH] = '\0';

    if (ssid[0] == '\0') {
        return false;
    }

    esp_err = wifi_app_set_sta_credentials(ssid, sizeof(ssid), pass, sizeof(pass));
    if (esp_err != ESP_OK) {
        ESP_LOGW(TAG, "invalid STA credentials in NVS: %s", esp_err_to_name(esp_err));
        return false;
    }

    return true;
}

esp_err_t app_nvs_clear_sta_creds(void)
{
    nvs_handle handle;
    esp_err_t esp_err;
    ESP_LOGI(TAG, "app_nvs_clear_sta_creds: clearing sta credentials from flash");
    
    esp_err = nvs_open(app_nvs_sta_creds_namespace, NVS_READWRITE, &handle);
    if(esp_err != ESP_OK)
    {
        ESP_LOGE(TAG, "error opening nvs handle: %s", esp_err_to_name(esp_err));
        return esp_err;
    }
    //erase specific key credentials. may add data to NVS later on, do not wipe all.
    for(size_t i = 0; i < sizeof(sta_cred_keys) / sizeof(sta_cred_keys[0]) && esp_err == ESP_OK; i++)
    {
        esp_err = nvs_erase_key(handle, sta_cred_keys[i]);
        if(esp_err == ESP_ERR_NVS_NOT_FOUND)
        {
            esp_err = ESP_OK; 
        }
        else if(esp_err != ESP_OK)
        {
            ESP_LOGE(TAG, "unable to delete '%s': %s -- check for a corrupted NVS partition",
                    sta_cred_keys[i], esp_err_to_name(esp_err));
        }
    }
    if(esp_err == ESP_OK)
    {
        esp_err = nvs_commit(handle);
        if(esp_err != ESP_OK)
        {
            ESP_LOGE(TAG, "nvs_commit failed: %s", esp_err_to_name(esp_err));
        }
    }
    nvs_close(handle); 
    if(esp_err == ESP_OK)
    {
        ESP_LOGI(TAG, "cleared NVS credentials");
    }
    return esp_err;
}
