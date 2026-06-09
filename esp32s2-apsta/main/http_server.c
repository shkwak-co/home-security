#include "http_server.h"
#include "config.h"

#include <string.h>
#include <stdio.h>
#include "esp_http_server.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

static const char *TAG = "http_server";

static uint8_t          *s_image_buf  = NULL;
static size_t            s_image_size = 0;
static SemaphoreHandle_t s_image_mutex;

/* ── Auto-refresh HTML viewer ────────────────────────── */

#define XSTRINGIFY(x) #x
#define STRINGIFY(x)  XSTRINGIFY(x)

static const char *HTML_PAGE =
    "<!DOCTYPE html><html><head>"
    "<meta charset='utf-8'>"
    "<title>Security Cam</title>"
    "<style>body{background:#111;display:flex;justify-content:center;"
    "align-items:center;height:100vh;margin:0;}"
    "img{max-width:100%;max-height:100vh;border:2px solid #0f0;}</style>"
    "</head><body>"
    "<img id='cam' src='/image'/>"
    "<script>"
    "setInterval(()=>{"
    "  document.getElementById('cam').src='/image?t='+Date.now();"
    "}," STRINGIFY(HTML_REFRESH_MS) ");"
    "</script></body></html>";

/* ── Handler: GET / ──────────────────────────────────── */

static esp_err_t handler_root(httpd_req_t *req)
{
    httpd_resp_set_type(req, "text/html");
    httpd_resp_sendstr(req, HTML_PAGE);
    return ESP_OK;
}

/* ── Handler: GET /image ─────────────────────────────── */

static esp_err_t handler_image(httpd_req_t *req)
{
    xSemaphoreTake(s_image_mutex, portMAX_DELAY);

    if (s_image_size == 0) {
        xSemaphoreGive(s_image_mutex);
        httpd_resp_send_err(req, HTTPD_404_NOT_FOUND, "No image available");
        return ESP_OK;
    }

    httpd_resp_set_type(req, "image/jpeg");
    httpd_resp_set_hdr(req, "Cache-Control", "no-cache");
    esp_err_t err = httpd_resp_send(req, (char *)s_image_buf, s_image_size);
    xSemaphoreGive(s_image_mutex);

    ESP_LOGI(TAG, "Image served %zu bytes", s_image_size);
    return err;
}

/* ── Handler: POST /upload ───────────────────────────── */

static esp_err_t handler_upload(httpd_req_t *req)
{
    size_t total = req->content_len;
    if (total == 0 || total > IMAGE_BUF_SIZE) {
        ESP_LOGW(TAG, "Invalid upload size: %zu", total);
        httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Invalid size");
        return ESP_FAIL;
    }

    xSemaphoreTake(s_image_mutex, portMAX_DELAY);

    size_t received = 0;
    int    ret      = 0;
    while (received < total) {
        ret = httpd_req_recv(req, (char *)s_image_buf + received,
                             total - received);
        if (ret <= 0) {
            if (ret == HTTPD_SOCK_ERR_TIMEOUT) continue;
            xSemaphoreGive(s_image_mutex);
            ESP_LOGE(TAG, "Receive error: %d", ret);
            return ESP_FAIL;
        }
        received += ret;
    }
    s_image_size = received;
    xSemaphoreGive(s_image_mutex);

    ESP_LOGI(TAG, "Image received %zu bytes", s_image_size);
    httpd_resp_sendstr(req, "OK");
    return ESP_OK;
}

/* ── Handler: GET /status ────────────────────────────── */

static esp_err_t handler_status(httpd_req_t *req)
{
    char buf[128];
    snprintf(buf, sizeof(buf),
             "{\"image_size\":%zu,\"buf_limit\":%d}",
             s_image_size, IMAGE_BUF_SIZE);
    httpd_resp_set_type(req, "application/json");
    httpd_resp_sendstr(req, buf);
    return ESP_OK;
}

/* ── Public API ──────────────────────────────────────── */

esp_err_t http_server_start(void)
{
    s_image_buf = malloc(IMAGE_BUF_SIZE);
    if (!s_image_buf) {
        ESP_LOGE(TAG, "Image buffer allocation failed");
        return ESP_ERR_NO_MEM;
    }
    s_image_mutex = xSemaphoreCreateMutex();

    httpd_config_t cfg    = HTTPD_DEFAULT_CONFIG();
    cfg.server_port       = HTTP_PORT;
    cfg.max_uri_handlers  = 8;
    cfg.recv_wait_timeout = 10;
    cfg.send_wait_timeout = 10;
    /* Larger stack to handle big image uploads */
    cfg.stack_size        = 8192;

    httpd_handle_t server;
    ESP_ERROR_CHECK(httpd_start(&server, &cfg));

    static const httpd_uri_t uris[] = {
        { .uri = "/",       .method = HTTP_GET,  .handler = handler_root   },
        { .uri = "/image",  .method = HTTP_GET,  .handler = handler_image  },
        { .uri = "/upload", .method = HTTP_POST, .handler = handler_upload },
        { .uri = "/status", .method = HTTP_GET,  .handler = handler_status },
    };
    for (int i = 0; i < 4; i++)
        ESP_ERROR_CHECK(httpd_register_uri_handler(server, &uris[i]));

    ESP_LOGI(TAG, "HTTP server started port=%d", HTTP_PORT);
    return ESP_OK;
}

size_t http_server_get_image_size(void)
{
    return s_image_size;
}
