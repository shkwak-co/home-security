# Motion Security Cam

A wireless motion-triggered security camera system built with 2× ESP32-S2 and 1× ESP32-CAM.

When the PIR sensor detects movement, the camera captures a JPEG image and the main controller broadcasts it over HTTP.

---

## Hardware

| Role | Board | Connection |
|------|-------|------------|
| Main controller | ESP32-S2 | Soft WiFi AP |
| Motion sensor node | ESP32-S2 | PIR sensor → GPIO4 |
| Camera node | ESP32-CAM (AI-Thinker) | OV2640 built-in |

### PIR Wiring (motion sensor node)

```
HC-SR501 (or compatible PIR)
  VCC  → 3.3V or 5V
  GND  → GND
  OUT  → GPIO4
```

> Most PIR modules output active-high, so pull-down is configured by default.
> To use a different GPIO, change `MOTION_GPIO` in `esp32s2-motion/main/config.h`.

---

## Data Flow

```
[PIR trigger]
     │  GPIO interrupt
     ▼
[ESP32-S2 motion node]
     │  ESP-NOW  MSG_MOTION_DETECTED
     ▼
[ESP32-S2 main controller]
     │  ESP-NOW  MSG_CAPTURE_REQUEST
     ▼
[ESP32-CAM]
     │  Capture JPEG
     │  HTTP POST /upload
     ▼
[ESP32-S2 main controller]
     │  Store image in buffer
     ▼
[Browser]  http://192.168.4.1/  (auto-refresh every 2 s)
```

- **Control messages** (motion detected, capture request): ESP-NOW — low latency, small payload
- **Image transfer**: HTTP POST over WiFi — handles large payloads

---

## Project Structure

```
Motion_Security_Cam/
├── esp32s2-apsta/          ← Main controller
│   └── main/
│       ├── main.c
│       ├── apsta.c/h       WiFi AP+STA
│       ├── espnow.c/h      ESP-NOW hub
│       └── http_server.c/h Image receive & serving
│
├── esp32s2-motion/         ← Motion sensor node
│   └── main/
│       ├── main.c
│       ├── motion.c/h      PIR interrupt
│       ├── wifi.c/h        ESP-NOW-only WiFi
│       └── espnow.c/h      Motion event sender
│
└── esp32cam/               ← Camera node
    └── main/
        ├── main.c
        ├── camera.c/h      OV2640 capture
        ├── wifi.c/h        WiFi STA
        ├── espnow.c/h      Capture trigger receiver
        └── http_client.c/h Image uploader
```

---

## Prerequisites

- [ESP-IDF v5.x](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/get-started/)
- The `esp32cam` node requires the `esp32-camera` component:

```bash
cd esp32cam
idf.py add-dependency "espressif/esp32-camera"
```

---

## Build & Flash

Each directory is an independent IDF project.

```bash
# Main controller
cd esp32s2-apsta
idf.py set-target esp32s2
idf.py build flash monitor

# Motion sensor node
cd esp32s2-motion
idf.py set-target esp32s2
idf.py build flash monitor

# Camera node
cd esp32cam
idf.py set-target esp32
idf.py build flash monitor
```

---

## First-Time Setup (MAC Address Registration)

ESP-NOW peers must be identified by MAC address. Do this once after the first flash.

**Step 1 – Read MAC addresses from monitor output**

```
Run: idf.py monitor
Look for lines like:
  W (xxx) wifi: AP MAC:  AA:BB:CC:DD:EE:FF
  W (xxx) wifi: STA MAC: AA:BB:CC:DD:EE:FE
```

**Step 2 – Update config.h in each project**

| File | Keys to update |
|------|----------------|
| `esp32s2-apsta/main/config.h` | `MOTION_SENSOR_MAC`, `CAM_NODE_MAC` |
| `esp32s2-motion/main/config.h` | `MAIN_CTRL_MAC` |
| `esp32cam/main/config.h` | `MAIN_CTRL_MAC` |

```c
#define MAIN_CTRL_MAC  {0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF}
```

**Step 3 – Rebuild and reflash**

---

## Web Viewer

Connect to the `SecurityCam_AP` network, then open a browser:

| URL | Content |
|-----|---------|
| `http://192.168.4.1/` | Auto-refresh viewer (every 2 s) |
| `http://192.168.4.1/image` | Latest JPEG image |
| `http://192.168.4.1/status` | JSON buffer status |

SSID and password are set in `esp32s2-apsta/main/config.h` (`AP_SSID` / `AP_PASSWORD`).

---

## Configuration Reference

### esp32s2-apsta/main/config.h

| Key | Default | Description |
|-----|---------|-------------|
| `AP_SSID` | `SecurityCam_AP` | Soft AP name |
| `AP_PASSWORD` | `securepass123` | AP password |
| `AP_CHANNEL` | `6` | WiFi channel (must match on all three nodes) |
| `IMAGE_BUF_SIZE` | `300 * 1024` | Max image buffer size (bytes) |
| `HTML_REFRESH_MS` | `2000` | Web viewer refresh interval (ms) |
| `STA_CONNECT` | `0` | Set to `1` to also connect to an upstream router |

### esp32s2-motion/main/config.h

| Key | Default | Description |
|-----|---------|-------------|
| `MOTION_GPIO` | `GPIO_NUM_4` | PIR output pin |
| `MOTION_DEBOUNCE_MS` | `2000` | Ignore repeated triggers within this window |
| `HEARTBEAT_INTERVAL_MS` | `10000` | Keep-alive send interval (ms) |

---

## Troubleshooting

**ESP-NOW send fails**
- Verify `AP_CHANNEL` / `ESPNOW_CHANNEL` is the same value across all three nodes.
- Confirm peer MAC addresses are correctly set in each `config.h`.

**Image upload fails**
- Check that the ESP32-CAM has joined `SecurityCam_AP` (visible in `idf.py monitor`).
- Increase `UPLOAD_TIMEOUT_MS` (default 5000 ms).

**Camera init fails**
- Hold GPIO0 to GND while flashing, then release after flash completes.
- Ensure the `esp32-camera` component is installed (`idf.py add-dependency`).
