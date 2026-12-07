/**
 * @file app_nvs.c
 * @author Daniel Albu (albud456@gmail.com)
 * @brief 
 * @version 0.1
 * @date 2027-12-08
 * 
 * @copyright Copyright (c) 2027
 * 
 */

#ifndef SYS_EVENT_C_
#define SYS_EVENT_C_

#include <stdbool.h>
#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"

// Wifi app event group handle and status bits. Signals if we are connecting from saved creds or http server input
static const EventBits_t WIFI_APP_CONNECTING_USING_SAVED_CREDS_BIT     = BIT0;
static const EventBits_t WIFI_APP_CONNECTING_FROM_HTTP_SERVER_BIT      = BIT1;
static const EventBits_t WIFI_APP_USER_REQUESTED_STA_DISCONNECT_BIT    = BIT2;
static const EventBits_t WIFI_APP_STA_CONNECTED_GOT_IP_BIT             = BIT3;
static const EventBits_t MQTT_CONNECTED_BIT                            = BIT4;
static const EventBits_t SNTP_CLOCK_SET_BIT                            = BIT5;

/**
 * @brief Initializes the private system event group.
 *
 * Creates the underlying FreeRTOS event group if it has not been initialized yet.
 *
 * @return
 *      - ESP_OK: Event group initialized successfully (or already initialized)
 *      - ESP_ERR_NO_MEM: Failed to allocate memory for the event group
 */
esp_err_t sys_event_init(void);

/**
 * @brief Sets one or more bits in the system event group.
 *
 * Signals events and wakes any tasks waiting on the specified bits.
 * Safe no-op if the event group is uninitialized or @p bits is 0.
 *
 * @note Must be called from a task or non-ISR context.
 *
 * @param bits Bitmask of event bits to set.
 */
void sys_event_set_bits(EventBits_t bits);

/**
 * @brief Clears one or more bits in the system event group.
 *
 * Resets the specified event flags back to 0.
 * Safe no-op if the event group is uninitialized or @p bits is 0.
 *
 * @param bits Bitmask of event bits to clear.
 */
void sys_event_clear_bits(EventBits_t bits);

/**
 * @brief Reads the current bits in the system event group without blocking.
 *
 * @return Current event bitmask, or 0 if the event group is uninitialized.
 */
EventBits_t sys_event_get_bits(void);

/**
 * @brief Blocks the calling task until specified event bits are set or a timeout expires.
 *
 * @param bits_to_wait_for Bitmask of event bits to wait on.
 * @param ticks_to_wait    Maximum time to block in FreeRTOS ticks (use portMAX_DELAY to wait indefinitely).
 * @param clear_on_exit    If true, clears @p bits_to_wait_for automatically when the wait condition is met.
 * @param wait_for_all     If true, waits until all bits in @p bits_to_wait_for are set (AND);
 *                             if false, wakes when any single bit is set (OR).
 *
 * @return Event bitmask captured at the moment the task unblocked or timed out (0 if uninitialized).
 */
EventBits_t sys_event_wait_bits(EventBits_t bits_to_wait_for, TickType_t ticks_to_wait, bool clear_on_exit, bool wait_for_all);

#endif