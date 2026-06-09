#pragma once

#include <stdint.h>

/* Max ESP-NOW payload size (ESP-NOW hard limit: 250 bytes) */
#define ESPNOW_PAYLOAD_MAX  244

typedef enum __attribute__((packed)) {
    MSG_MOTION_DETECTED = 0x01,  /* motion_sensor -> main_ctrl */
    MSG_CAPTURE_REQUEST = 0x02,  /* main_ctrl     -> cam_node  */
    MSG_CAPTURE_DONE    = 0x03,  /* cam_node      -> main_ctrl (optional) */
    MSG_HEARTBEAT       = 0x04,  /* bidirectional keep-alive */
} msg_type_t;

typedef struct __attribute__((packed)) {
    msg_type_t type;
    uint8_t    seq;
    uint16_t   data_len;
    uint8_t    data[ESPNOW_PAYLOAD_MAX];
} espnow_packet_t;
