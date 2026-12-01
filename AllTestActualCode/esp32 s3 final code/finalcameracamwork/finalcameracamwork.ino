#include "esp_camera.h"
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <UniversalTelegramBot.h>

const char* ssid = "Virinchi_College";
const char* password = "Virinchi#2083";

#define BOT_TOKEN "8604520774:AAERLs1QXxumDgChnZJNkjTRc9PGBLmcsFc"
#define CHAT_ID "5941724625"

// IMPORTANT: Changed from 13 → 14 (GPIO 13 is used by camera)
#define TRIGGER_PIN 14

// Camera pins for most ESP32-S3-CAM boards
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

WiFiClientSecure client;
UniversalTelegramBot bot(BOT_TOKEN, client);

void initCamera() {
  camera_config_t config;
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer   = LEDC_TIMER_0;
  config.pin_d0       = Y2_GPIO_NUM;
  config.pin_d1       = Y3_GPIO_NUM;
  config.pin_d2       = Y4_GPIO_NUM;
  config.pin_d3       = Y5_GPIO_NUM;
  config.pin_d4       = Y6_GPIO_NUM;
  config.pin_d5       = Y7_GPIO_NUM;
  config.pin_d6       = Y8_GPIO_NUM;
  config.pin_d7       = Y9_GPIO_NUM;
  config.pin_xclk     = XCLK_GPIO_NUM;
  config.pin_pclk     = PCLK_GPIO_NUM;
  config.pin_vsync    = VSYNC_GPIO_NUM;
  config.pin_href     = HREF_GPIO_NUM;
  config.pin_sccb_sda = SIOD_GPIO_NUM;
  config.pin_sccb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn     = PWDN_GPIO_NUM;
  config.pin_reset    = RESET_GPIO_NUM;
  
  config.xclk_freq_hz = 20000000;     // Better than 10MHz
  config.pixel_format = PIXFORMAT_JPEG;
  config.frame_size   = FRAMESIZE_QVGA;
  config.jpeg_quality = 12;
  config.fb_count     = 2;
  config.fb_location  = CAMERA_FB_IN_PSRAM;  // Important for S3
  config.grab_mode    = CAMERA_GRAB_WHEN_EMPTY;

  if (esp_camera_init(&config) != ESP_OK) {
    Serial.println("Camera init failed!");
    return;
  }
  Serial.println("Camera ready!");
}

void sendPhotoTelegram() {
  Serial.println("Capturing photo...");
  camera_fb_t* fb = esp_camera_fb_get();
  if (!fb) {
    Serial.println("Capture failed");
    return;
  }

  bot.sendMessage(CHAT_ID, "⚠️ Alert! Movement detected!", "");

  WiFiClientSecure clientSecure;
  clientSecure.setInsecure();

  String boundary = "boundary123";
  String head = "--" + boundary + "\r\n"
    "Content-Disposition: form-data; name=\"chat_id\"\r\n\r\n"
    + String(CHAT_ID) + "\r\n"
    "--" + boundary + "\r\n"
    "Content-Disposition: form-data; name=\"photo\"; filename=\"photo.jpg\"\r\n"
    "Content-Type: image/jpeg\r\n\r\n";

  String tail = "\r\n--" + boundary + "--\r\n";
  uint32_t totalLen = head.length() + fb->len + tail.length();

  if (clientSecure.connect("api.telegram.org", 443)) {
    clientSecure.println("POST /bot" + String(BOT_TOKEN) + "/sendPhoto HTTP/1.1");
    clientSecure.println("Host: api.telegram.org");
    clientSecure.println("Content-Type: multipart/form-data; boundary=" + boundary);
    clientSecure.println("Content-Length: " + String(totalLen));
    clientSecure.println();
    clientSecure.print(head);

    uint8_t* buf = fb->buf;
    size_t remaining = fb->len;
    while (remaining > 0) {
      size_t chunk = remaining > 1024 ? 1024 : remaining;
      clientSecure.write(buf, chunk);
      buf += chunk;
      remaining -= chunk;
    }
    clientSecure.print(tail);
    Serial.println("Photo sent to Telegram!");
  } else {
    Serial.println("Telegram connection failed!");
  }

  esp_camera_fb_return(fb);
  clientSecure.stop();
}

void setup() {
  Serial.begin(115200);
  delay(2000);
  Serial.println("\n=== Night Patrol Bot Starting ===");

  pinMode(TRIGGER_PIN, INPUT_PULLDOWN);

  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi Connected!");
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());

  client.setInsecure();
  initCamera();

  bot.sendMessage(CHAT_ID, "🤖 Night Patrol Bot Online!", "");
  Serial.println("Bot ready! Waiting for motion...");
}

void loop() {
  if (digitalRead(TRIGGER_PIN) == HIGH) {
    Serial.println("Motion detected!");
    sendPhotoTelegram();
    delay(8000);   // Wait 8 seconds before next photo
  }
  delay(50);
}