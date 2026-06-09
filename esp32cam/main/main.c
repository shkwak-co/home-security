#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "nvs_flash.h"
#include "esp_log.h"

#include "camera.h"
#include "wifi.h"
#include "espnow.h"
#include "http_client.h"
#include "config.h"

static const char *TAG = "main";

/* ── Capture semaphore (ESP-NOW callback -> capture task) */
static SemaphoreHandle_t s_capture_sem;

/* ── ESP-NOW capture request callback ────────────────── */

static void on_capture_trigger(void)
{
    /* Wake the capture task via semaphore */
    xSemaphoreGive(s_capture_sem);
}

/* ── Capture & upload task ───────────────────────────── */

static void capture_task(void *arg)
{
    for (;;) {
        /* Wait for trigger */
        xSemaphoreTake(s_capture_sem, portMAX_DELAY);

        ESP_LOGI(TAG, "Capture triggered");

        /* Flash ON -> capture -> Flash OFF */
        camera_flash(true);
        vTaskDelay(pdMS_TO_TICKS(50));   /* let flash stabilize */

        camera_fb_t *fb = camera_capture();
        camera_flash(false);

        if (!fb) {
            ESP_LOGE(TAG, "Capture failed, skipping");
            continue;
        }

        /* HTTP POST image to main controller */
        esp_err_t err = http_post_image(fb->buf, fb->len);
        camera_return_fb(fb);

        if (err == ESP_OK) {
            /* Notify main controller that capture is done (optional) */
            espnow_send_capture_done();
        }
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

    s_capture_sem = xSemaphoreCreateBinary();

    /* Camera must be initialized before WiFi to avoid GPIO conflicts */
    ESP_ERROR_CHECK(camera_init());

    /* Connect to main controller AP */
    if (wifi_sta_init() != ESP_OK) {
        ESP_LOGE(TAG, "WiFi connection failed – restarting");
        esp_restart();
    }

    /* Init ESP-NOW after WiFi is connected */
    ESP_ERROR_CHECK(espnow_init(on_capture_trigger));

    /* Start capture task */
    xTaskCreate(capture_task, "capture_task", 8192, NULL, 6, NULL);

    ESP_LOGI(TAG, "=== ESP32-CAM node ready ===");
    ESP_LOGI(TAG, "Waiting for capture trigger...");
}
