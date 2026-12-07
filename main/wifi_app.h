/**
 * @file wifi_app.h
 * @author Daniel Albu (albud456@gmail.com)
 * @brief 
 * @version 0.1
 * @date 2025-12-08
 * 
 * @copyright Copyright (c) 2025
 * 
 */
#ifndef WIFI_APP_H_
#define WIFI_APP_H_

#include "esp_netif.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_wifi.h"

//Callback typedef
typedef void (*wifi_connected_event_callback_t)(void);

//Wifi app settings
#define WIFI_AP_SSID            "TempNode-C6"           //access point name
#define WIFI_AP_PASSWORD        "123456789"             //password to connect
#define WIFI_AP_CHANNEL         1                       //ap channel used
#define WIFI_AP_SSID_HIDDEN     0                       //0 - visible, 1 - hidden (ESP-IDF ssid_hidden)
#define WIFI_AP_MAX_CONNECTIONS 2                       //max num devices that can connect
#define WIFI_AP_BEACON_INTERVAL 100                     //beacon interval in ms
#define WIFI_AP_IP              "192.168.0.1"           //AP IP address
#define WIFI_AP_GATEWAY         "192.168.0.1"           //AP Gateway
#define WIFI_AP_NETMASK         "255.255.255.0"         //AP Netmask
#define WIFI_AP_BANDWIDTH       WIFI_BW_HT20            //AP Bandwidth
#define WIFI_STA_POWER_SAVE     WIFI_PS_NONE            //STA Power save mode
#define MAXIMUM_SSID_LENGTH     32                      //Maximum SSID length (IEEE Standard is 32)
#define MAXIMUM_PASSWORD_LENGTH 64                      //Maximum Password length (IEEE Standard is 64)
#define MAXIMUM_CONNECTION_RETRIES  5  

//define netif objects for station and access point
extern esp_netif_t* esp_netif_station;
extern esp_netif_t* esp_netif_ap;

/**
 * @brief Message ID's for the WIFI application task
 * @note expand as needed
 */
typedef enum wifi_app_message
{
    WIFI_APP_MSG_START_HTTP_SERVER = 0,
    WIFI_APP_MSG_CONNECTING_FROM_HTTP_SERVER,
    WIFI_APP_MSG_STA_CONNECTED_WITH_IP,
    WIFI_APP_MSG_USER_REQUESTED_STA_DISCONNECT,
    WIFI_APP_MSG_LOAD_SAVED_CREDENTIALS,
    WIFI_APP_MSG_STA_DISCONNECTED
} wifi_app_msg_e;

/**
 * @brief structure for message queue
 * @note expand for future messages
 */
typedef struct wifi_app_queue_message
{
    wifi_app_msg_e msgID;
} wifi_app_queue_msg_t;

/**
 * @brief sends msg to queue
 * @param msgID message id of type wifi_app_msg_e
 * @return pdTRUE if a msg was succesfully sent to queue, otherwise pdFALSE
 */
BaseType_t wifi_app_send_message(wifi_app_msg_e msgID);

/**
 * @brief starts wifi RTOS task
 * 
 */
void wifi_app_start(void);

/**
 * @brief Set the station (router) credentials and start connecting.
 *
 * Each string must be null-terminated within its stated capacity; if no
 * terminator is found within the capacity, the call fails.
 *
 * @param ssid      SSID buffer. The string must be 1 to 32 bytes.
 * @param ssid_cap  Size of the SSID buffer in bytes, including the terminator.
 * @param pass      Password buffer. The string must be empty (open network)
 *                  or 8 to 63 characters.
 * @param pass_cap  Size of the password buffer in bytes, including the terminator.
 *
 * @return
 *  - ESP_OK                 Config applied and connection attempt started
 *  - ESP_ERR_INVALID_ARG    NULL pointer, missing terminator, or length out of range
 *  - ESP_ERR_INVALID_STATE  Wifi not initialized
 *  - Other esp_err_t        Error returned by the wifi driver
 */
esp_err_t wifi_app_set_sta_credentials(const char* ssid, size_t ssid_cap, const char* pass, size_t pass_cap);


/**
 * @brief Getter for the Access Point (AP) SSID into a caller-provided buffer
 *
 * Reads up to 32 bytes from the internal static s_wifi_config.ap.ssid buffer
 *
 * @param out_ssid Destination buffer for the null-terminated SSID string. Must not be NULL.
 * @param out_cap  Total byte capacity of out_ssid. Must be at least
 *                 SSID length + 1 (up to 33 bytes for a full 32-byte SSID).
 *
 * @return
 *     - ESP_OK: SSID copied and null-terminated in out_ssid.
 *     - ESP_ERR_INVALID_ARG: out_ssid is NULL or out_cap is 0.
 *     - ESP_ERR_INVALID_SIZE: out_cap cannot hold the SSID plus '\0'.
 */
esp_err_t wifi_app_get_ap_ssid(char *out_ssid, size_t out_cap);

/**
 * @brief Copy the Station (STA) SSID into a caller-provided buffer.
 *
 * @param out_ssid Destination buffer for the null-terminated SSID string.
 *                      Must not be NULL.
 * @param out_cap  Total byte capacity of out_ssid. Must be at least
 *                      SSID length + 1 (up to 33 bytes for a full 32-byte SSID).
 *
 * @return
 *     - ESP_OK: SSID copied and null-terminated in out_ssid.
 *     - ESP_ERR_INVALID_ARG: out_ssid is NULL or out_cap is 0.
 *     - ESP_ERR_INVALID_SIZE: out_cap cannot hold the SSID plus '\0'.
 */
esp_err_t wifi_app_get_sta_ssid(char *out_ssid, size_t out_cap);

/**
 * @brief Copy the Station (STA) password into a caller-provided buffer.
 *
 * @param out_password Destination buffer for the null-terminated password
 *                          string. Must not be NULL.
 * @param out_cap      Total byte capacity of out_password. Must be at least
 *                          password length + 1 (up to 65 bytes for a full
 *                          64-byte WPA2 password).
 *
 * @return
 *     - ESP_OK: Password copied and null-terminated in out_password.
 *     - ESP_ERR_INVALID_ARG: out_password is NULL or out_cap is 0.
 *     - ESP_ERR_INVALID_SIZE: out_cap cannot hold the password plus '\0'.
 */
esp_err_t wifi_app_get_sta_password(char *out_password, size_t out_cap);

/**
 * @brief sets the callback function
 * 
 */
void wifi_app_set_callback(wifi_connected_event_callback_t cb);

/**
 * @brief calls the callback function
 * 
 */
void wifi_app_trigger_callback(void);

#endif /*WIFI_APP_H_*/