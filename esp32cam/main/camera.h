#pragma once

#include "esp_err.h"
#include "esp_camera.h"

/**
 * Initialize the camera using the AI-Thinker ESP32-CAM pin map.
 * Default: JPEG format, SVGA (800×600).
 */
esp_err_t camera_init(void);

/**
 * Capture a JPEG frame.
 * The returned fb must be released with camera_return_fb() after use.
 * @return  Frame buffer pointer, or NULL on failure.
 */
camera_fb_t *camera_capture(void);

/** Return a frame buffer to the driver (frees internal memory). */
void camera_return_fb(camera_fb_t *fb);

/** Turn the flash LED on or off. */
void camera_flash(bool on);
