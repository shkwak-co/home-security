#pragma once

/* ── PIR sensor GPIO ─────────────────────────────────── */
#define MOTION_GPIO         GPIO_NUM_4
#define MOTION_DEBOUNCE_MS  2000   /* ignore repeated triggers within this window (ms) */

/* ── ESP-NOW channel (must match the main controller AP channel) */
#define ESPNOW_CHANNEL      6

/* ── Main controller MAC (replace after flashing)
   Check "AP MAC:" in idf.py monitor output            */
#define MAIN_CTRL_MAC       {0xFF,0xFF,0xFF,0xFF,0xFF,0xFF}

/* ── Heartbeat send interval ─────────────────────────── */
#define HEARTBEAT_INTERVAL_MS  10000
