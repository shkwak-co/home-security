#pragma once

#include "esp_err.h"

/**
 * Initialize ESP-NOW (call after WiFi has started).
 * Registers the main controller as a peer.
 */
esp_err_t espnow_init(void);

/** Send MSG_MOTION_DETECTED to the main controller. */
esp_err_t espnow_send_motion(void);

/** Send MSG_HEARTBEAT to the main controller. */
esp_err_t espnow_send_heartbeat(void);
