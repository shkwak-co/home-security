#pragma once

#include "esp_err.h"
#include "msg_types.h"

/**
 * Initialize ESP-NOW.
 * Must be called after WiFi has started.
 */
esp_err_t espnow_init(void);

/**
 * Send a packet to a specific MAC address.
 * @param mac  Target MAC address (6 bytes)
 * @param pkt  Pointer to the packet to send
 */
esp_err_t espnow_send(const uint8_t *mac, const espnow_packet_t *pkt);

/**
 * Send MSG_CAPTURE_REQUEST to the cam_node.
 * Uses CAM_NODE_MAC from config.h.
 */
esp_err_t espnow_request_capture(void);

/**
 * Register an application-level receive callback.
 * The callback should return quickly or hand off to a queue.
 */
typedef void (*espnow_recv_cb_t)(const uint8_t *src_mac,
                                 const espnow_packet_t *pkt);
void espnow_set_recv_callback(espnow_recv_cb_t cb);
