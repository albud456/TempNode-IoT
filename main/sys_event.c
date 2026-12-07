#include "sys_event.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "freertos/task.h"
#include "esp_check.h"

static const char *TAG = "sys_event";

static EventGroupHandle_t s_sys_events;


esp_err_t sys_event_init(void)
{
    if (s_sys_events != NULL) {
        return ESP_OK;
    }

    s_sys_events = xEventGroupCreate();
    ESP_RETURN_ON_FALSE(s_sys_events != NULL, ESP_ERR_NO_MEM, TAG, "Failed to create event group");
    return ESP_OK;
}

void sys_event_set_bits(EventBits_t bits)
{
    if (s_sys_events == NULL || bits == 0) {
        return;
    }
    xEventGroupSetBits(s_sys_events, bits);
}

void sys_event_clear_bits(EventBits_t bits)
{
    if (s_sys_events == NULL || bits == 0) {
        return;
    }
    xEventGroupClearBits(s_sys_events, bits);
}

EventBits_t sys_event_get_bits(void)
{
    if (s_sys_events == NULL) {
        return 0;
    }
    return xEventGroupGetBits(s_sys_events);
}

EventBits_t sys_event_wait_bits(EventBits_t bits_to_wait_for,
                                TickType_t ticks_to_wait,
                                bool clear_on_exit,
                                bool wait_for_all)
{
    if (s_sys_events == NULL || bits_to_wait_for == 0) {
        return 0;
    }
    return xEventGroupWaitBits(s_sys_events,
                               bits_to_wait_for,
                               clear_on_exit ? pdTRUE : pdFALSE,
                               wait_for_all ? pdTRUE : pdFALSE,
                               ticks_to_wait);
}