/*
  CAPTURA DE DATASET POR CABLE USB - GOOUUU ESP32-S3-CAM
  --------------------------------------------------------
  Version PlatformIO del sketch original (captura_dataset_goouuu_s3cam.ino).
  Toma una foto cuando recibe el comando 's' por Serial y la envia por el
  mismo cable USB. El script captura_dataset.py (corre en la PC) la recibe
  y la guarda como JPEG. No necesita SD ni WiFi, solo el cable USB.

  PINOUT: Configurado para GOOUUU ESP32-S3-CAM (mismo pinout que
  CAMERA_MODEL_ESP32S3_EYE).

  PROTOCOLO usado para enviar la imagen:
    IMG_START\n
    SIZE:<bytes>\n
    <datos JPEG crudos, exactamente <bytes> bytes>
    IMG_END\n
*/

#include <Arduino.h>
#include "esp_camera.h"

// ================================================
// PINOUT - GOOUUU ESP32-S3-CAM
// ================================================
#define PWDN_GPIO_NUM     -1
#define RESET_GPIO_NUM    -1
#define XCLK_GPIO_NUM     15
#define SIOD_GPIO_NUM     4
#define SIOC_GPIO_NUM     5
#define Y9_GPIO_NUM       16
#define Y8_GPIO_NUM       17
#define Y7_GPIO_NUM       18
#define Y6_GPIO_NUM       12
#define Y5_GPIO_NUM       10
#define Y4_GPIO_NUM       8
#define Y3_GPIO_NUM       9
#define Y2_GPIO_NUM       11
#define VSYNC_GPIO_NUM    6
#define HREF_GPIO_NUM     7
#define PCLK_GPIO_NUM     13

bool initCamera() {
  camera_config_t config = {};  // inicializa todo en cero primero, evita valores basura
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer = LEDC_TIMER_0;
  config.pin_d0 = Y2_GPIO_NUM;
  config.pin_d1 = Y3_GPIO_NUM;
  config.pin_d2 = Y4_GPIO_NUM;
  config.pin_d3 = Y5_GPIO_NUM;
  config.pin_d4 = Y6_GPIO_NUM;
  config.pin_d5 = Y7_GPIO_NUM;
  config.pin_d6 = Y8_GPIO_NUM;
  config.pin_d7 = Y9_GPIO_NUM;
  config.pin_xclk = XCLK_GPIO_NUM;
  config.pin_pclk = PCLK_GPIO_NUM;
  config.pin_vsync = VSYNC_GPIO_NUM;
  config.pin_href = HREF_GPIO_NUM;
  config.pin_sccb_sda = SIOD_GPIO_NUM;
  config.pin_sccb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn = PWDN_GPIO_NUM;
  config.pin_reset = RESET_GPIO_NUM;
  config.xclk_freq_hz = 20000000;
  config.pixel_format = PIXFORMAT_JPEG;
  config.grab_mode = CAMERA_GRAB_WHEN_EMPTY; // clave: evita captura continua que desborda el buffer

  // QVGA (320x240) por defecto: no depende de PSRAM, asi que
  // funciona aunque la PSRAM no este bien configurada. Es suficiente
  // resolucion para armar el dataset de FOMO.
  config.fb_count = 1;
  config.fb_location = CAMERA_FB_IN_DRAM;

  if (psramFound()) {
    // Si detecta PSRAM disponible, aprovecha mejor calidad/buffer doble
    Serial.println("PSRAM detectada, usando VGA.");
    config.frame_size = FRAMESIZE_VGA; // 640x480
    config.jpeg_quality = 10;
    config.fb_count = 2;
    config.fb_location = CAMERA_FB_IN_PSRAM;
  } else {
    Serial.println("Sin PSRAM detectada, usando QVGA (esto es normal y funciona bien).");
    config.frame_size = FRAMESIZE_QVGA; // 320x240
    config.jpeg_quality = 12;
  }

  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("esp_camera_init fallo con codigo: 0x%x\n", err);
    return false;
  }
  return true;
}

void sendPhotoOverSerial() {
  camera_fb_t * fb = esp_camera_fb_get();
  if (!fb) {
    Serial.println("ERROR_CAPTURE");
    return;
  }

  Serial.println("IMG_START");
  Serial.print("SIZE:");
  Serial.println(fb->len);
  Serial.write(fb->buf, fb->len);
  Serial.println();
  Serial.println("IMG_END");

  esp_camera_fb_return(fb);
}

void setup() {
  Serial.begin(115200);
  
  // ESPERA INDEFINIDAMENTE A QUE ABRAS EL MONITOR
  while (!Serial) { 
    delay(10); 
  }
  
  // AHORA SEGURO QUE EL MONITOR ESTÁ ABIERTO
  Serial.println("Monitor conectado, inicializando cámara...");
  delay(500);

  if (!initCamera()) {
    Serial.println("ERROR_CAMERA_INIT");
    while (true) { delay(1000); }
  }

  Serial.println("READY");
}

void loop() {
  if (Serial.available()) {
    char cmd = Serial.read();
    if (cmd == 's') {
      sendPhotoOverSerial();
    }
    // Cualquier otro caracter (saltos de linea, etc.) se ignora
  }
}