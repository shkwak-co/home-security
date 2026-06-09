#pragma once

#include "esp_err.h"

/** Motion detection event callback type. */
typedef void (*motion_event_cb_t)(void);

/**
 * Initialize the PIR sensor GPIO.
 * @param cb  Callback invoked on motion detection (must not be NULL)
 */
esp_err_t motion_init(motion_event_cb_t cb);
