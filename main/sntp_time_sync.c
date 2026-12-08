
#include <stdlib.h>
#include <time.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_sntp.h"

#include "sntp_time_sync.h"
#include "tasks_common.h"
#include "http_server.h"
#include "wifi_app.h"
#include "sys_event.h"

static const char *TAG = "sntp_time_sync";

bool sntp_time_sync_is_synced(void)
{
    time_t now = time(NULL);
    struct tm utc_info = {0};
    gmtime_r(&now, &utc_info);
    return utc_info.tm_year >= (2026 - 1900);
}

/**
 * @brief Callback runs when a sync has been detected, sets sync bit
 * 
 * @param tv returned from esp
 */
static void sntp_sync_cb(struct timeval *tv)
{
    (void)tv;
    if (sntp_time_sync_is_synced()) {
        sys_event_set_bits(SNTP_CLOCK_SET_BIT);
        ESP_LOGI(TAG, "SNTP clock synchronized");
    }
}

/**
 * @brief initialize SNTP service using SNTP_OPMODE_POLL mode.
 * 
 */
static esp_err_t sntp_time_sync_init_sntp(void)
{
    ESP_LOGI(TAG, "Initializing SNTP service");

    const char *ntp_server = "pool.ntp.org";

    if ((sys_event_get_bits() & WIFI_APP_STA_CONNECTED_GOT_IP_BIT) == 0) {
        ESP_LOGW(TAG, "Cannot init SNTP: Wi-Fi IP not acquired");
        return ESP_ERR_INVALID_STATE;
    }

    if (ntp_server == NULL || ntp_server[0] == '\0') {
        ESP_LOGE(TAG, "Invalid NTP server hostname");
        return ESP_ERR_INVALID_ARG;
    }

    if (esp_sntp_enabled()) {
        ESP_LOGD(TAG, "SNTP already initialized");
        return ESP_OK;
    }

    ESP_LOGI(TAG, "Initializing SNTP service");
    sntp_setoperatingmode(SNTP_OPMODE_POLL);
    sntp_setservername(0, ntp_server);
    sntp_set_time_sync_notification_cb(sntp_sync_cb);

    // Initialize the server
    sntp_init();

    // Set timezone
    setenv("TZ", "UTC0", 1);
    tzset();
    // Let the http server know
    http_server_monitor_send_message(HTTP_MSG_TIME_SYNC_SERVICE_INITIALIZED);
    
    return ESP_OK;
}


/**
 * @brief gets the current time and if its not up to date,
 * the sntp_time_sync_init_sntp function is called
 * 
 */
 static void sntp_time_sync_print_time(void)
 {
    time_t now = time(NULL);
    struct tm utc_info = {0};
    char time_str[32] = {0};

    gmtime_r(&now, &utc_info);

    if (utc_info.tm_year < (2026 - 1900)) {
        ESP_LOGI(TAG, "UTC time not synced yet");
        return;
    }

    strftime(time_str, sizeof(time_str), "%Y-%m-%d %H:%M:%S UTC", &utc_info);
    ESP_LOGI(TAG, "Current UTC time: %s", time_str);
}

char* sntp_time_sync_get_time(void)
{
    static char time_buffer[100] = {0};

    if (!sntp_time_sync_is_synced()) {
        ESP_LOGI(TAG, "Time has not been initialized yet");
        snprintf(time_buffer, sizeof(time_buffer), "unsynced");
        return time_buffer;
    }
    time_t now = time(NULL);
    struct tm utc_info = {0};
    gmtime_r(&now, &utc_info);

    strftime(time_buffer, sizeof(time_buffer), "%d.%m.%Y %H:%M:%S", &utc_info);
    ESP_LOGI(TAG, "Current time info: %s", time_buffer);

    return time_buffer;
}

/**
 * @brief task to get the sntp time
 * @param arg pvParam
 * 
 */
static void sntp_time_sync_task(void *pvParam)
{
    // Wifi must be connected to pull time
    sys_event_wait_bits(WIFI_APP_STA_CONNECTED_GOT_IP_BIT,
                                            portMAX_DELAY,
                                            false,
                                            false);
    // Initialize the sntp sync
    if (sntp_time_sync_init_sntp() != ESP_OK) {
        ESP_LOGE(TAG, "SNTP initialization failed");
    }

    for(;;)
    {
        
        sntp_time_sync_print_time();
        // Edit as needed, currently rechecks time sync every 10s.
        vTaskDelay(10000/portTICK_PERIOD_MS);
    }
    vTaskDelete(NULL);
}

void sntp_time_sync_start(void)
{
    xTaskCreatePinnedToCore(&sntp_time_sync_task, 
                            "sntp_time_sync", 
                            SNTP_TIME_SYNC_TASK_STACK_SIZE, 
                            NULL, 
                            SNTP_TIME_SYNC_TASK_PRIORITY,
                            NULL,
                            SNTP_TIME_SYNC_TASK_CORE_ID
                            );
}