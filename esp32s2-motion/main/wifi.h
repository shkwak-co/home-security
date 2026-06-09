#pragma once

#include "esp_err.h"

/**
 * Initialize WiFi for ESP-NOW use only.
 * Does not connect to any AP — only sets the channel.
 * (The WiFi driver must be started for ESP-NOW to work.)
 */
esp_err_t wifi_espnow_init(void);
