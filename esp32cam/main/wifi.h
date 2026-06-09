#pragma once

#include "esp_err.h"

/**
 * Initialize WiFi in STA mode and connect to the main controller AP.
 * Returns ESP_OK on success, ESP_FAIL if max retries are exceeded.
 */
esp_err_t wifi_sta_init(void);
