#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "nvs_flash.h"
#include "esp_log.h"

#include "apsta.h"
#include "espnow.h"
#include "http_server.h"
#include "msg_types.h"

static const char *TAG = "main";

/* ── ESP-NOW receive event queue ─────────────────────── */

#define EVENT_QUEUE_LEN 8

typedef struct {
    uint8_t       src_mac[6];
    espnow_packet_t pkt;
} recv_event_t;

static QueueHandle_t s_event_queue;

/* ── ESP-NOW receive callback (ISR-safe) ─────────────── */

static void on_espnow_recv(const uint8_t *src_mac, const espnow_packet_t *pkt)
{
    recv_event_t ev;
    memcpy(ev.src_mac, src_mac, 6);
    memcpy(&ev.pkt, pkt, sizeof(espnow_packet_t));
    xQueueSendFromISR(s_event_queue, &ev, NULL);
}

/* ── Main event processing task ──────────────────────── */

static void event_task(void *arg)
{
    recv_event_t ev;
    for (;;) {
        if (xQueueReceive(s_event_queue, &ev, pdMS_TO_TICKS(5000)) == pdTRUE) {
            switch (ev.pkt.type) {
            case MSG_MOTION_DETECTED:
                ESP_LOGI(TAG, "Motion detected! (src=" MACSTR ") -> requesting capture",
                         MAC2STR(ev.src_mac));
                espnow_request_capture();
                break;

            case MSG_CAPTURE_DONE:
                ESP_LOGI(TAG, "Capture done notification (src=" MACSTR ")",
                         MAC2STR(ev.src_mac));
                break;

            case MSG_HEARTBEAT:
                ESP_LOGD(TAG, "Heartbeat (src=" MACSTR ")", MAC2STR(ev.src_mac));
                break;

            default:
                ESP_LOGW(TAG, "Unknown msg type=0x%02X", ev.pkt.type);
                break;
            }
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

    s_event_queue = xQueueCreate(EVENT_QUEUE_LEN, sizeof(recv_event_t));

    /* Start WiFi AP+STA */
    ESP_ERROR_CHECK(apsta_init());

    /* Init ESP-NOW and register receive callback */
    ESP_ERROR_CHECK(espnow_init());
    espnow_set_recv_callback(on_espnow_recv);

    /* Start HTTP server */
    ESP_ERROR_CHECK(http_server_start());

    /* Event processing task */
    xTaskCreate(event_task, "event_task", 4096, NULL, 5, NULL);

    ESP_LOGI(TAG, "=== Main controller ready ===");
    ESP_LOGI(TAG, "AP SSID: %s  /  connect at http://192.168.4.1", "SecurityCam_AP");
}
