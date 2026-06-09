#pragma once

/* ── Main controller AP credentials ─────────────────── */
#define AP_SSID         "SecurityCam_AP"
#define AP_PASSWORD     "securepass123"
#define AP_CHANNEL      6

/* ── Main controller address (default soft-AP gateway) ─ */
#define MAIN_CTRL_IP    "192.168.4.1"
#define UPLOAD_URL      "http://192.168.4.1/upload"

/* ── Main controller MAC for ESP-NOW (replace after flash) */
#define MAIN_CTRL_MAC   {0xFF,0xFF,0xFF,0xFF,0xFF,0xFF}

/* ── Flash LED GPIO (AI-Thinker ESP32-CAM) ──────────── */
#define FLASH_GPIO      GPIO_NUM_4

/* ── HTTP upload timeout ─────────────────────────────── */
#define UPLOAD_TIMEOUT_MS  5000
