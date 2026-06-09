#pragma once

#include "esp_err.h"
#include "msg_types.h"

/**
 * Initialize ESP-NOW (call after WiFi STA is connected).
 * @param on_trigger  Callback invoked when MSG_CAPTURE_REQUEST is received.
 */
typedef void (*capture_trigger_cb_t)(void);
esp_err_t espnow_init(capture_trigger_cb_t on_trigger);

/** Send MSG_CAPTURE_DONE to the main controller. */
esp_err_t espnow_send_capture_done(void);
