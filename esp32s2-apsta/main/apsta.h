#pragma once

#include "esp_err.h"

/**
 * Initialize WiFi in AP+STA mode.
 * - AP:  soft access point for local nodes (ESP32-CAM, etc.)
 * - STA: optional connection to an upstream router (see STA_CONNECT in config.h)
 */
esp_err_t apsta_init(void);

/** Returns the number of stations currently connected to the AP. */
int apsta_get_connected_sta_count(void);
