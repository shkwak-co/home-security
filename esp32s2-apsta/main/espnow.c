#include "espnow.h"
#include "config.h"

#include <string.h>
#include "esp_now.h"
#include "esp_wifi.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

static const char *TAG = "espnow";

static espnow_recv_cb_t  s_user_recv_cb = NULL;
static SemaphoreHandle_t s_send_sem     = NULL;

/* ── Internal callbacks ──────────────────────────────── */

static void espnow_send_cb(const uint8_t *mac, esp_now_send_status_t status)
{
    if (status != ESP_NOW_SEND_SUCCESS)
        ESP_LOGW(TAG, "Send failed -> " MACSTR, MAC2STR(mac));
    xSemaphoreGive(s_send_sem);
}

static void espnow_recv_cb(const esp_now_recv_info_t *info,
                            const uint8_t *data, int data_len)
{
    if (data_len < (int)sizeof(espnow_packet_t) - ESPNOW_PAYLOAD_MAX) {
        ESP_LOGW(TAG, "Packet too short: %d", data_len);
        return;
    }
    const espnow_packet_t *pkt = (const espnow_packet_t *)data;
    ESP_LOGI(TAG, "Recv type=0x%02X seq=%u src=" MACSTR,
             pkt->type, pkt->seq, MAC2STR(info->src_addr));

    if (s_user_recv_cb)
        s_user_recv_cb(info->src_addr, pkt);
}

/* ── Peer registration helper ────────────────────────── */

static void add_peer(const uint8_t *mac)
{
    if (esp_now_is_peer_exist(mac))
        return;

    esp_now_peer_info_t peer = {
        .channel = AP_CHANNEL,
        .ifidx   = WIFI_IF_AP,
        .encrypt = false,
    };
    memcpy(peer.peer_addr, mac, ESP_NOW_ETH_ALEN);
    ESP_ERROR_CHECK(esp_now_add_peer(&peer));
    ESP_LOGI(TAG, "Peer added " MACSTR, MAC2STR(mac));
}

/* ── Public API ──────────────────────────────────────── */

esp_err_t espnow_init(void)
{
    s_send_sem = xSemaphoreCreateBinary();
    if (!s_send_sem) return ESP_ERR_NO_MEM;

    ESP_ERROR_CHECK(esp_now_init());
    ESP_ERROR_CHECK(esp_now_register_send_cb(espnow_send_cb));
    ESP_ERROR_CHECK(esp_now_register_recv_cb(espnow_recv_cb));

    /* Register known peers */
    const uint8_t motion_mac[] = MOTION_SENSOR_MAC;
    const uint8_t cam_mac[]    = CAM_NODE_MAC;
    add_peer(motion_mac);
    add_peer(cam_mac);

    ESP_LOGI(TAG, "ESP-NOW initialized");
    return ESP_OK;
}

esp_err_t espnow_send(const uint8_t *mac, const espnow_packet_t *pkt)
{
    /* Auto-register peer if not yet known */
    add_peer(mac);

    size_t send_len = sizeof(msg_type_t) + sizeof(uint8_t) + sizeof(uint16_t)
                      + pkt->data_len;
    if (send_len > 250) send_len = 250;

    esp_err_t err = esp_now_send(mac, (const uint8_t *)pkt, send_len);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "esp_now_send failed: %s", esp_err_to_name(err));
        return err;
    }
    /* Wait for send completion (up to 1 s) */
    xSemaphoreTake(s_send_sem, pdMS_TO_TICKS(1000));
    return ESP_OK;
}

esp_err_t espnow_request_capture(void)
{
    static uint8_t seq = 0;
    const uint8_t cam_mac[] = CAM_NODE_MAC;

    espnow_packet_t pkt = {
        .type     = MSG_CAPTURE_REQUEST,
        .seq      = seq++,
        .data_len = 0,
    };
    ESP_LOGI(TAG, "Sending capture request -> " MACSTR, MAC2STR(cam_mac));
    return espnow_send(cam_mac, &pkt);
}

void espnow_set_recv_callback(espnow_recv_cb_t cb)
{
    s_user_recv_cb = cb;
}
