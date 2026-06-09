#include "espnow.h"
#include "config.h"
#include "msg_types.h"

#include <string.h>
#include "esp_now.h"
#include "esp_wifi.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

static const char *TAG = "espnow";

static SemaphoreHandle_t s_send_sem;
static uint8_t           s_seq = 0;

static const uint8_t k_main_mac[] = MAIN_CTRL_MAC;

/* ── Send completion callback ────────────────────────── */

static void send_cb(const uint8_t *mac, esp_now_send_status_t status)
{
    if (status != ESP_NOW_SEND_SUCCESS)
        ESP_LOGW(TAG, "Send failed -> " MACSTR, MAC2STR(mac));
    else
        ESP_LOGD(TAG, "Send OK -> " MACSTR, MAC2STR(mac));
    xSemaphoreGive(s_send_sem);
}

/* ── Common send helper ──────────────────────────────── */

static esp_err_t send_packet(msg_type_t type)
{
    espnow_packet_t pkt = {
        .type     = type,
        .seq      = s_seq++,
        .data_len = 0,
    };
    size_t len = sizeof(msg_type_t) + sizeof(uint8_t) + sizeof(uint16_t);

    esp_err_t err = esp_now_send(k_main_mac, (uint8_t *)&pkt, len);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "esp_now_send failed: %s", esp_err_to_name(err));
        return err;
    }
    xSemaphoreTake(s_send_sem, pdMS_TO_TICKS(1000));
    return ESP_OK;
}

/* ── Public API ──────────────────────────────────────── */

esp_err_t espnow_init(void)
{
    s_send_sem = xSemaphoreCreateBinary();
    if (!s_send_sem) return ESP_ERR_NO_MEM;

    ESP_ERROR_CHECK(esp_now_init());
    ESP_ERROR_CHECK(esp_now_register_send_cb(send_cb));

    esp_now_peer_info_t peer = {
        .channel = ESPNOW_CHANNEL,
        .ifidx   = WIFI_IF_STA,
        .encrypt = false,
    };
    memcpy(peer.peer_addr, k_main_mac, ESP_NOW_ETH_ALEN);
    ESP_ERROR_CHECK(esp_now_add_peer(&peer));

    ESP_LOGI(TAG, "ESP-NOW initialized  peer=" MACSTR, MAC2STR(k_main_mac));
    return ESP_OK;
}

esp_err_t espnow_send_motion(void)
{
    ESP_LOGI(TAG, "Sending MSG_MOTION_DETECTED");
    return send_packet(MSG_MOTION_DETECTED);
}

esp_err_t espnow_send_heartbeat(void)
{
    ESP_LOGD(TAG, "Sending MSG_HEARTBEAT");
    return send_packet(MSG_HEARTBEAT);
}
