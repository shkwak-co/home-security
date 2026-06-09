#include "http_client.h"
#include "config.h"

#include "esp_http_client.h"
#include "esp_log.h"

static const char *TAG = "http_client";

static esp_err_t http_event_handler(esp_http_client_event_t *evt)
{
    switch (evt->event_id) {
    case HTTP_EVENT_ERROR:
        ESP_LOGW(TAG, "HTTP error");
        break;
    case HTTP_EVENT_ON_DATA:
        ESP_LOGD(TAG, "Response: %.*s", evt->data_len, (char *)evt->data);
        break;
    default:
        break;
    }
    return ESP_OK;
}

esp_err_t http_post_image(const uint8_t *buf, size_t len)
{
    esp_http_client_config_t cfg = {
        .url            = UPLOAD_URL,
        .method         = HTTP_METHOD_POST,
        .timeout_ms     = UPLOAD_TIMEOUT_MS,
        .event_handler  = http_event_handler,
        .buffer_size    = 1024,
        .buffer_size_tx = 1024,
    };

    esp_http_client_handle_t client = esp_http_client_init(&cfg);
    if (!client) {
        ESP_LOGE(TAG, "HTTP client init failed");
        return ESP_FAIL;
    }

    esp_http_client_set_header(client, "Content-Type", "image/jpeg");
    esp_http_client_set_post_field(client, (const char *)buf, (int)len);

    esp_err_t err = esp_http_client_perform(client);
    if (err == ESP_OK) {
        int status = esp_http_client_get_status_code(client);
        ESP_LOGI(TAG, "Upload done HTTP %d (%zu bytes)", status, len);
    } else {
        ESP_LOGE(TAG, "Upload failed: %s", esp_err_to_name(err));
    }

    esp_http_client_cleanup(client);
    return err;
}
