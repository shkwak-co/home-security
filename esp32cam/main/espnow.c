#include "espnow.h"
#include "config.h"

#include <string.h>
#include "esp_now.h"
#include "esp_wifi.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"

static const char *TAG = "espnow";

static capture_trigger_cb_t s_trigger_cb = NULL;
static SemaphoreHandle_t    s_send_sem;
static uint8_t              s_seq = 0;

static const uint8_t k_main_mac[] = MAIN_CTRL_MAC;

/* ── Callbacks ───────────────────────────────────────── */

static void send_cb(const uint8_t *mac, esp_now_send_status_t status)
{
    xSemaphoreGive(s_send_sem);
}

/* Dispatch task keeps recv_cb short even though it is not called from ISR */
static TaskHandle_t s_trigger_task;

static void trigger_dispatch_task(void *arg)
{
    for (;;) {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        if (s_trigger_cb) s_trigger_cb();
    }
}

static void recv_cb(const esp_now_recv_info_t *info,
                    const uint8_t *data, int data_len)
{
    if (data_len < 1) return;
    const espnow_packet_t *pkt = (const espnow_packet_t *)data;

    ESP_LOGI(TAG, "Recv type=0x%02X src=" MACSTR,
             pkt->type, MAC2STR(info->src_addr));

    if (pkt->type == MSG_CAPTURE_REQUEST) {
        BaseType_t woken = pdFALSE;
        xTaskNotifyFromISR(s_trigger_task, 0, eNoAction, &woken);
        portYIELD_FROM_ISR(woken);
    }
}

/* ── Public API ──────────────────────────────────────── */

esp_err_t espnow_init(capture_trigger_cb_t on_trigger)
{
    s_trigger_cb = on_trigger;
    s_send_sem   = xSemaphoreCreateBinary();
    if (!s_send_sem) return ESP_ERR_NO_MEM;

    xTaskCreate(trigger_dispatch_task, "trig_disp", 4096,
                NULL, 10, &s_trigger_task);

    ESP_ERROR_CHECK(esp_now_init());
    ESP_ERROR_CHECK(esp_now_register_send_cb(send_cb));
    ESP_ERROR_CHECK(esp_now_register_recv_cb(recv_cb));

    esp_now_peer_info_t peer = {
        .channel = AP_CHANNEL,
        .ifidx   = WIFI_IF_STA,
        .encrypt = false,
    };
    memcpy(peer.peer_addr, k_main_mac, ESP_NOW_ETH_ALEN);
    ESP_ERROR_CHECK(esp_now_add_peer(&peer));

    ESP_LOGI(TAG, "ESP-NOW initialized  peer=" MACSTR, MAC2STR(k_main_mac));
    return ESP_OK;
}

esp_err_t espnow_send_capture_done(void)
{
    espnow_packet_t pkt = {
        .type     = MSG_CAPTURE_DONE,
        .seq      = s_seq++,
        .data_len = 0,
    };
    size_t len = sizeof(msg_type_t) + sizeof(uint8_t) + sizeof(uint16_t);
    esp_err_t err = esp_now_send(k_main_mac, (uint8_t *)&pkt, len);
    if (err == ESP_OK)
        xSemaphoreTake(s_send_sem, pdMS_TO_TICKS(1000));
    return err;
}
