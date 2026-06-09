#include "motion.h"
#include "config.h"

#include "driver/gpio.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_timer.h"

static const char      *TAG         = "motion";
static motion_event_cb_t s_user_cb  = NULL;
static int64_t           s_last_us  = 0;   /* timestamp of last trigger (µs) */

/* ── GPIO ISR ────────────────────────────────────────── */

static void IRAM_ATTR gpio_isr_handler(void *arg)
{
    int64_t now          = esp_timer_get_time();
    int64_t debounce_us  = (int64_t)MOTION_DEBOUNCE_MS * 1000;

    if ((now - s_last_us) < debounce_us)
        return;    /* within debounce window – ignore */

    s_last_us = now;

    if (s_user_cb) {
        /* Notify dispatch task to keep the ISR short */
        BaseType_t woken = pdFALSE;
        xTaskNotifyFromISR(*(TaskHandle_t *)arg, 0, eNoAction, &woken);
        portYIELD_FROM_ISR(woken);
    }
}

/* ── Callback dispatch task ──────────────────────────── */

static TaskHandle_t s_dispatch_task;

static void motion_dispatch_task(void *arg)
{
    for (;;) {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        ESP_LOGI(TAG, "Motion detected!");
        if (s_user_cb) s_user_cb();
    }
}

/* ── Public API ──────────────────────────────────────── */

esp_err_t motion_init(motion_event_cb_t cb)
{
    if (!cb) return ESP_ERR_INVALID_ARG;
    s_user_cb = cb;

    /* Create dispatch task before ISR so the handle is valid */
    xTaskCreate(motion_dispatch_task, "motion_disp", 2048,
                NULL, 10, &s_dispatch_task);

    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << MOTION_GPIO),
        .mode         = GPIO_MODE_INPUT,
        .pull_up_en   = GPIO_PULLDOWN_ENABLE,   /* PIR output is active-high */
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type    = GPIO_INTR_POSEDGE,
    };
    ESP_ERROR_CHECK(gpio_config(&io_conf));
    ESP_ERROR_CHECK(gpio_install_isr_service(0));
    ESP_ERROR_CHECK(gpio_isr_handler_add(MOTION_GPIO,
                                         gpio_isr_handler,
                                         &s_dispatch_task));

    ESP_LOGI(TAG, "PIR sensor initialized GPIO%d", MOTION_GPIO);
    return ESP_OK;
}
