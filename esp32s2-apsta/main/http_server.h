#pragma once

#include "esp_err.h"
#include <stddef.h>

/**
 * Start the HTTP server.
 * Endpoints:
 *   GET  /        - auto-refresh HTML viewer
 *   GET  /image   - latest JPEG image
 *   POST /upload  - image upload from cam_node
 *   GET  /status  - JSON status
 */
esp_err_t http_server_start(void);

/** Returns the size in bytes of the stored image, or 0 if none. */
size_t http_server_get_image_size(void);
