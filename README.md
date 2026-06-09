# Motion Security Cam

ESP32-S2 2대 + ESP32-CAM 1대로 구성하는 무선 모션 보안 카메라 시스템.

PIR 센서가 움직임을 감지하면 카메라가 자동 촬영하고, 메인 컨트롤러가 이미지를 HTTP로 브로드캐스팅한다.

---

## 하드웨어 구성

| 역할 | 보드 | 주요 연결 |
|------|------|-----------|
| 메인 컨트롤러 | ESP32-S2 | WiFi AP (소프트) |
| 모션 센서 노드 | ESP32-S2 | PIR 센서 → GPIO4 |
| 카메라 노드 | ESP32-CAM (AI-Thinker) | OV2640 카메라 내장 |

### PIR 센서 배선 (모션 센서 노드)

```
HC-SR501 (또는 호환 PIR)
  VCC  → 3.3V 또는 5V
  GND  → GND
  OUT  → GPIO4
```

> PIR 모듈 대부분이 출력 Active-High이므로 Pull-down이 기본 설정되어 있음.  
> 다른 GPIO를 사용하려면 `esp32s2-motion/main/config.h` 의 `MOTION_GPIO` 수정.

---

## 통신 흐름

```
[PIR 감지]
     │  GPIO 인터럽트
     ▼
[ESP32-S2 모션 노드]
     │  ESP-NOW  MSG_MOTION_DETECTED
     ▼
[ESP32-S2 메인 컨트롤러]
     │  ESP-NOW  MSG_CAPTURE_REQUEST
     ▼
[ESP32-CAM]
     │  카메라 촬영 (JPEG)
     │  HTTP POST /upload
     ▼
[ESP32-S2 메인 컨트롤러]
     │  이미지 버퍼 저장
     ▼
[브라우저]  http://192.168.4.1/  (2초 자동 새로고침)
```

- **제어 메시지** (모션 감지, 캡처 요청): ESP-NOW (저지연, 소량)
- **이미지 전송**: WiFi HTTP POST (대용량 지원)

---

## 프로젝트 구조

```
Motion_Security_Cam/
├── esp32s2-apsta/          ← 메인 컨트롤러
│   └── main/
│       ├── main.c
│       ├── apsta.c/h       WiFi AP+STA
│       ├── espnow.c/h      ESP-NOW 허브
│       └── http_server.c/h 이미지 수신 & 서빙
│
├── esp32s2-motion/         ← 모션 센서 노드
│   └── main/
│       ├── main.c
│       ├── motion.c/h      PIR 인터럽트
│       ├── wifi.c/h        ESP-NOW 전용 WiFi
│       └── espnow.c/h      모션 이벤트 전송
│
└── esp32cam/               ← 카메라 노드
    └── main/
        ├── main.c
        ├── camera.c/h      OV2640 캡처
        ├── wifi.c/h        WiFi STA
        ├── espnow.c/h      캡처 트리거 수신
        └── http_client.c/h 이미지 업로드
```

---

## 환경 준비

- [ESP-IDF v5.x](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/get-started/)
- esp32cam 노드는 `esp32-camera` 컴포넌트 필요:

```bash
cd esp32cam
idf.py add-dependency "espressif/esp32-camera"
```

---

## 빌드 & 플래시

각 디렉토리에서 독립적으로 빌드한다.

```bash
# 메인 컨트롤러
cd esp32s2-apsta
idf.py set-target esp32s2
idf.py build flash monitor

# 모션 센서 노드
cd esp32s2-motion
idf.py set-target esp32s2
idf.py build flash monitor

# 카메라 노드
cd esp32cam
idf.py set-target esp32
idf.py build flash monitor
```

---

## 처음 설정 (MAC 주소 등록)

ESP-NOW 피어 인식을 위해 각 장치의 MAC 주소를 한 번 확인해야 한다.

**1단계 – 각 장치 플래시 후 MAC 확인**

```
idf.py monitor 실행 → 부팅 로그에서 확인:
  W (xxx) wifi: AP MAC: AA:BB:CC:DD:EE:FF
  W (xxx) wifi: STA MAC: AA:BB:CC:DD:EE:FE
```

**2단계 – config.h 에 MAC 입력**

| 파일 | 수정할 항목 |
|------|-------------|
| `esp32s2-apsta/main/config.h` | `MOTION_SENSOR_MAC`, `CAM_NODE_MAC` |
| `esp32s2-motion/main/config.h` | `MAIN_CTRL_MAC` |
| `esp32cam/main/config.h` | `MAIN_CTRL_MAC` |

```c
// 예시
#define MAIN_CTRL_MAC  {0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF}
```

**3단계 – 재빌드 & 재플래시**

---

## 웹 뷰어 접속

메인 컨트롤러 AP에 접속 후 브라우저에서 열기:

| 주소 | 내용 |
|------|------|
| `http://192.168.4.1/` | 자동 새로고침 뷰어 (2초) |
| `http://192.168.4.1/image` | 최신 JPEG 이미지 직접 |
| `http://192.168.4.1/status` | 버퍼 상태 JSON |

AP SSID / 비밀번호는 `esp32s2-apsta/main/config.h` 의 `AP_SSID` / `AP_PASSWORD`.

---

## 주요 설정값

### esp32s2-apsta/main/config.h

| 항목 | 기본값 | 설명 |
|------|--------|------|
| `AP_SSID` | `SecurityCam_AP` | 소프트 AP 이름 |
| `AP_PASSWORD` | `securepass123` | AP 비밀번호 |
| `AP_CHANNEL` | `6` | WiFi 채널 (세 장치 동일해야 함) |
| `IMAGE_BUF_SIZE` | `300 * 1024` | 이미지 최대 버퍼 (bytes) |
| `HTML_REFRESH_MS` | `2000` | 웹 뷰어 새로고침 간격 (ms) |
| `STA_CONNECT` | `0` | `1`로 변경 시 외부 공유기 연결 |

### esp32s2-motion/main/config.h

| 항목 | 기본값 | 설명 |
|------|--------|------|
| `MOTION_GPIO` | `GPIO_NUM_4` | PIR 출력 핀 |
| `MOTION_DEBOUNCE_MS` | `2000` | 연속 감지 무시 시간 |
| `HEARTBEAT_INTERVAL_MS` | `10000` | 생존 신호 전송 간격 |

---

## 문제 해결

**ESP-NOW 전송 실패**
- 세 장치의 `AP_CHANNEL` / `ESPNOW_CHANNEL` 이 동일한지 확인.
- 피어 MAC이 올바르게 입력되었는지 확인.

**이미지 업로드 실패**
- ESP32-CAM이 `SecurityCam_AP` AP에 연결되었는지 `idf.py monitor` 로 확인.
- `UPLOAD_TIMEOUT_MS` 를 늘려볼 것 (기본 5초).

**카메라 초기화 실패**
- ESP32-CAM GPIO0 를 GND에 연결한 채 플래시 후, 플래시 완료 시 GND 제거.
- `esp32-camera` 컴포넌트가 설치되었는지 확인 (`idf.py add-dependency`).
