idf_component_register(
    SRCS
        "main.c"
        "camera.c"
        "wifi.c"
        "espnow.c"
        "http_client.c"
    INCLUDE_DIRS "."
    REQUIRES
        esp_http_client
        esp_camera
)
