#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs_flash.h"
#include "esp_log.h"

#include "wifi.h"
#include "espnow.h"
#include "motion.h"
#include "config.h"

static const char *TAG = "main";

/* ── Motion detection callback ───────────────────────── */

static void on_motion_detected(void)
{
    ESP_LOGI(TAG, "PIR triggered -> sending ESP-NOW");
    espnow_send_motion();
}

/* ── Heartbeat task ──────────────────────────────────── */

static void heartbeat_task(void *arg)
{
    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(HEARTBEAT_INTERVAL_MS));
        espnow_send_heartbeat();
    }
}

/* ── app_main ─────────────────────────────────────────── */

void app_main(void)
{
    /* NVS init */
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES ||
        err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ESP_ERROR_CHECK(nvs_flash_init());
    }

    /* Init WiFi for ESP-NOW only (no AP association, channel fixed) */
    ESP_ERROR_CHECK(wifi_espnow_init());

    /* Init ESP-NOW */
    ESP_ERROR_CHECK(espnow_init());

    /* Init PIR sensor */
    ESP_ERROR_CHECK(motion_init(on_motion_detected));

    /* Heartbeat task */
    xTaskCreate(heartbeat_task, "heartbeat", 2048, NULL, 3, NULL);

    ESP_LOGI(TAG, "=== Motion sensor node ready ===");
    ESP_LOGI(TAG, "Waiting for motion on GPIO%d...", MOTION_GPIO);
}
