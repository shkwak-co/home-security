#include "apsta.h"
#include "config.h"

#include <string.h>
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"

static const char *TAG = "apsta";

static EventGroupHandle_t s_wifi_event_group;
#define STA_CONNECTED_BIT  BIT0
#define STA_FAIL_BIT       BIT1

static int s_sta_retry = 0;
#define STA_MAX_RETRY 5

static void wifi_event_handler(void *arg, esp_event_base_t base,
                                int32_t id, void *data)
{
    if (base == WIFI_EVENT) {
        switch (id) {
        case WIFI_EVENT_AP_STACONNECTED: {
            wifi_event_ap_staconnected_t *ev = data;
            ESP_LOGI(TAG, "Station joined AP  MAC=" MACSTR " AID=%d",
                     MAC2STR(ev->mac), ev->aid);
            break;
        }
        case WIFI_EVENT_AP_STADISCONNECTED: {
            wifi_event_ap_stadisconnected_t *ev = data;
            ESP_LOGI(TAG, "Station left AP    MAC=" MACSTR " AID=%d",
                     MAC2STR(ev->mac), ev->aid);
            break;
        }
#if STA_CONNECT
        case WIFI_EVENT_STA_START:
            esp_wifi_connect();
            break;
        case WIFI_EVENT_STA_DISCONNECTED:
            if (s_sta_retry < STA_MAX_RETRY) {
                esp_wifi_connect();
                s_sta_retry++;
                ESP_LOGW(TAG, "STA reconnect attempt %d/%d", s_sta_retry, STA_MAX_RETRY);
            } else {
                xEventGroupSetBits(s_wifi_event_group, STA_FAIL_BIT);
            }
            break;
#endif
        default:
            break;
        }
    } else if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t *ev = data;
        ESP_LOGI(TAG, "STA got IP: " IPSTR, IP2STR(&ev->ip_info.ip));
        s_sta_retry = 0;
        xEventGroupSetBits(s_wifi_event_group, STA_CONNECTED_BIT);
    }
}

esp_err_t apsta_init(void)
{
    s_wifi_event_group = xEventGroupCreate();

    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());

    esp_netif_create_default_wifi_ap();
    esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    ESP_ERROR_CHECK(esp_event_handler_instance_register(
        WIFI_EVENT, ESP_EVENT_ANY_ID, wifi_event_handler, NULL, NULL));
    ESP_ERROR_CHECK(esp_event_handler_instance_register(
        IP_EVENT, IP_EVENT_STA_GOT_IP, wifi_event_handler, NULL, NULL));

    /* ── AP config ───────────────────────────────────── */
    wifi_config_t ap_cfg = {
        .ap = {
            .ssid            = AP_SSID,
            .ssid_len        = (uint8_t)strlen(AP_SSID),
            .channel         = AP_CHANNEL,
            .password        = AP_PASSWORD,
            .max_connection  = AP_MAX_CONN,
            .authmode        = WIFI_AUTH_WPA2_PSK,
            .pmf_cfg.required = false,
        },
    };
    if (strlen(AP_PASSWORD) == 0)
        ap_cfg.ap.authmode = WIFI_AUTH_OPEN;

    /* ── STA config ──────────────────────────────────── */
    wifi_config_t sta_cfg = {
        .sta = {
            .ssid     = STA_SSID,
            .password = STA_PASSWORD,
            .threshold.authmode = WIFI_AUTH_WPA2_PSK,
        },
    };

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_APSTA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_AP,  &ap_cfg));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &sta_cfg));
    ESP_ERROR_CHECK(esp_wifi_start());

    ESP_LOGI(TAG, "AP started SSID=%s CH=%d", AP_SSID, AP_CHANNEL);

#if STA_CONNECT
    EventBits_t bits = xEventGroupWaitBits(s_wifi_event_group,
                           STA_CONNECTED_BIT | STA_FAIL_BIT,
                           pdFALSE, pdFALSE,
                           pdMS_TO_TICKS(10000));
    if (bits & STA_CONNECTED_BIT) {
        ESP_LOGI(TAG, "Connected to upstream AP");
    } else {
        ESP_LOGW(TAG, "Upstream AP connection failed – running AP-only");
    }
#endif

    return ESP_OK;
}

int apsta_get_connected_sta_count(void)
{
    wifi_sta_list_t sta_list;
    if (esp_wifi_ap_get_sta_list(&sta_list) != ESP_OK)
        return 0;
    return sta_list.num;
}
