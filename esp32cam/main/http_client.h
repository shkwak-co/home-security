#pragma once

#include "esp_err.h"
#include <stddef.h>
#include <stdint.h>

/**
 * HTTP POST a JPEG image to the main controller's /upload endpoint.
 * @param buf  Pointer to JPEG data
 * @param len  Data length in bytes
 * @return ESP_OK on success, error code otherwise
 */
esp_err_t http_post_image(const uint8_t *buf, size_t len);
