#pragma once

/* ── AP configuration ────────────────────────────────── */
#define AP_SSID         "SecurityCam_AP"
#define AP_PASSWORD     "securepass123"
#define AP_CHANNEL      6
#define AP_MAX_CONN     4

/* ── Upstream STA configuration (optional) ───────────── */
#define STA_SSID        "YourHomeWiFi"
#define STA_PASSWORD    "YourPassword"
#define STA_CONNECT     0          /* 1: connect to external AP, 0: AP-only */

/* ── HTTP server ─────────────────────────────────────── */
#define HTTP_PORT       80
#define IMAGE_BUF_SIZE  (300 * 1024)   /* max receive image size: 300 KB */
#define HTML_REFRESH_MS 2000           /* web viewer auto-refresh interval (ms) */

/* ── ESP-NOW peer MACs (replace with real values after flash) ─
   Use {0xFF,...} for broadcast until MACs are known              */
#define MOTION_SENSOR_MAC  {0xFF,0xFF,0xFF,0xFF,0xFF,0xFF}
#define CAM_NODE_MAC       {0xFF,0xFF,0xFF,0xFF,0xFF,0xFF}

/* ── HTTP endpoint paths ─────────────────────────────── */
#define HTTP_UPLOAD_URI "/upload"
#define HTTP_IMAGE_URI  "/image"
#define HTTP_STATUS_URI "/status"
#define HTTP_ROOT_URI   "/"
