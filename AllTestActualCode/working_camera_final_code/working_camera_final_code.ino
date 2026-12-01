#include "esp_camera.h"
#include <WiFi.h>
#include <WiFiClientSecure.h>

// ============================================================
// WIFI
// ============================================================

const char* ssid = "Virinchi_College";
const char* password = "Virinchi#2083";

#define BOT_TOKEN "8604520774:AAERLs1QXxumDgChnZJNkjTRc9PGBLmcsFc" 
#define CHAT_ID "5941724625"


// ============================================================
// ARDUINO TRIGGER
// YOUR EXISTING WIRING:
// ESP GPIO13 <----> Arduino D7
// ============================================================

#define CAM_TRIGGER 13


// ============================================================
// CAMERA PINS
// ============================================================

#define PWDN_GPIO_NUM    -1
#define RESET_GPIO_NUM   -1

#define XCLK_GPIO_NUM    15
#define SIOD_GPIO_NUM     4
#define SIOC_GPIO_NUM     5

#define Y9_GPIO_NUM      16
#define Y8_GPIO_NUM      17
#define Y7_GPIO_NUM      18
#define Y6_GPIO_NUM      12
#define Y5_GPIO_NUM      10
#define Y4_GPIO_NUM       8
#define Y3_GPIO_NUM       9
#define Y2_GPIO_NUM      11

#define VSYNC_GPIO_NUM    6
#define HREF_GPIO_NUM     7
#define PCLK_GPIO_NUM    13


// ============================================================
// CAMERA INITIALIZATION
// ============================================================

bool initCamera()
{
  Serial0.println();
  Serial0.println("Initializing camera...");

  camera_config_t config;

  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer   = LEDC_TIMER_0;

  config.pin_d0 = Y2_GPIO_NUM;
  config.pin_d1 = Y3_GPIO_NUM;
  config.pin_d2 = Y4_GPIO_NUM;
  config.pin_d3 = Y5_GPIO_NUM;
  config.pin_d4 = Y6_GPIO_NUM;
  config.pin_d5 = Y7_GPIO_NUM;
  config.pin_d6 = Y8_GPIO_NUM;
  config.pin_d7 = Y9_GPIO_NUM;

  config.pin_xclk  = XCLK_GPIO_NUM;
  config.pin_pclk  = PCLK_GPIO_NUM;
  config.pin_vsync = VSYNC_GPIO_NUM;
  config.pin_href  = HREF_GPIO_NUM;

  config.pin_sccb_sda = SIOD_GPIO_NUM;
  config.pin_sccb_scl = SIOC_GPIO_NUM;

  config.pin_pwdn  = PWDN_GPIO_NUM;
  config.pin_reset = RESET_GPIO_NUM;

  config.xclk_freq_hz = 20000000;
  config.pixel_format = PIXFORMAT_JPEG;

  config.frame_size   = FRAMESIZE_QVGA;
  config.jpeg_quality = 12;

  config.fb_count     = 1;
  config.fb_location  = CAMERA_FB_IN_PSRAM;
  config.grab_mode    = CAMERA_GRAB_WHEN_EMPTY;


  esp_err_t err = esp_camera_init(&config);

  if (err != ESP_OK)
  {
    Serial0.print("CAMERA INIT FAILED: 0x");
    Serial0.println(err, HEX);

    return false;
  }

  Serial0.println("CAMERA INITIALIZED SUCCESSFULLY!");

  return true;
}


// ============================================================
// TELEGRAM
// ============================================================

bool sendPhotoToTelegram(camera_fb_t* fb)
{
  WiFiClientSecure client;

  client.setInsecure();

  Serial0.println();
  Serial0.println("Connecting to Telegram...");

  if (!client.connect("api.telegram.org", 443))
  {
    Serial0.println("ERROR: Telegram connection failed!");
    return false;
  }

  Serial0.println("Telegram HTTPS connected.");


  String boundary = "ESP32S3CameraBoundary";


  String part1 =
    "--" + boundary + "\r\n"
    "Content-Disposition: form-data; name=\"chat_id\"\r\n\r\n" +
    String(CHAT_ID) +
    "\r\n";


  String part2 =
    "--" + boundary + "\r\n"
    "Content-Disposition: form-data; name=\"photo\"; filename=\"photo.jpg\"\r\n"
    "Content-Type: image/jpeg\r\n\r\n";


  String ending =
    "\r\n--" + boundary + "--\r\n";


  size_t totalLength =
    part1.length() +
    part2.length() +
    fb->len +
    ending.length();


  client.print(
    "POST /bot" +
    String(BOT_TOKEN) +
    "/sendPhoto HTTP/1.1\r\n"
  );

  client.println("Host: api.telegram.org");

  client.println(
    "Content-Type: multipart/form-data; boundary=" +
    boundary
  );

  client.println(
    "Content-Length: " +
    String(totalLength)
  );

  client.println("Connection: close");

  client.println();


  client.print(part1);
  client.print(part2);


  // Send JPEG

  Serial0.print("Sending JPEG: ");
  Serial0.print(fb->len);
  Serial0.println(" bytes");


  size_t offset = 0;

  while (offset < fb->len)
  {
    size_t remaining = fb->len - offset;

    size_t chunk =
      remaining > 1024 ? 1024 : remaining;


    size_t written =
      client.write(
        fb->buf + offset,
        chunk
      );


    if (written != chunk)
    {
      Serial0.println("ERROR: JPEG transmission failed!");

      client.stop();

      return false;
    }


    offset += written;
  }


  client.print(ending);


  Serial0.println("JPEG completely sent.");
  Serial0.println("Waiting for Telegram...");


  unsigned long start = millis();


  while (!client.available())
  {
    if (millis() - start > 15000)
    {
      Serial0.println("ERROR: Telegram timeout!");

      client.stop();

      return false;
    }

    delay(10);
  }


  String response = "";


  while (client.available())
  {
    response += client.readStringUntil('\n');
  }


  client.stop();


  if (response.indexOf("\"ok\":true") >= 0)
  {
    Serial0.println("TELEGRAM PHOTO SUCCESS!");

    return true;
  }


  Serial0.println("TELEGRAM PHOTO FAILED!");

  Serial0.println(response);

  return false;
}


// ============================================================
// CAPTURE + SEND
// ============================================================

void captureAndSendPhoto()
{
  Serial0.println();
  Serial0.println("================================");
  Serial0.println("TRIGGER RECEIVED");
  Serial0.println("CAPTURING PHOTO...");
  Serial0.println("================================");


  camera_fb_t* fb = esp_camera_fb_get();


  if (!fb)
  {
    Serial0.println("PHOTO CAPTURE FAILED!");

    return;
  }


  Serial0.println("PHOTO CAPTURE SUCCESS!");

  Serial0.print("Resolution: ");
  Serial0.print(fb->width);
  Serial0.print(" x ");
  Serial0.println(fb->height);

  Serial0.print("JPEG size: ");
  Serial0.print(fb->len);
  Serial0.println(" bytes");


  bool result = sendPhotoToTelegram(fb);


  esp_camera_fb_return(fb);


  if (result)
  {
    Serial0.println();
    Serial0.println("================================");
    Serial0.println("PHOTO SENT SUCCESSFULLY!");
    Serial0.println("================================");
  }
  else
  {
    Serial0.println();
    Serial0.println("================================");
    Serial0.println("PHOTO SEND FAILED!");
    Serial0.println("================================");
  }
}


// ============================================================
// SETUP
// ============================================================

void setup()
{
  Serial0.begin(115200);

  delay(2000);


  Serial0.println();
  Serial0.println("========================================");
  Serial0.println("NIGHT PATROL ESP32-S3 CAMERA");
  Serial0.println("========================================");


  // ==========================================================
  // TRIGGER
  // ==========================================================

  pinMode(CAM_TRIGGER, INPUT);

  Serial0.print("Arduino trigger GPIO: ");
  Serial0.println(CAM_TRIGGER);


  // ==========================================================
  // WIFI
  // ==========================================================

  Serial0.println();
  Serial0.println("Connecting to WiFi...");

  WiFi.mode(WIFI_STA);

  WiFi.begin(ssid, password);


  int attempts = 0;


  while (
    WiFi.status() != WL_CONNECTED &&
    attempts < 60
  )
  {
    delay(500);

    Serial0.print(".");

    attempts++;
  }


  Serial0.println();


  if (WiFi.status() != WL_CONNECTED)
  {
    Serial0.println("WIFI CONNECTION FAILED!");

    while (true)
    {
      delay(1000);
    }
  }

  Serial0.println();
Serial0.println("TESTING TELEGRAM HTTPS...");

WiFiClientSecure testClient;
testClient.setInsecure();

if (testClient.connect("api.telegram.org", 443))
{
    Serial0.println("TELEGRAM HTTPS TEST: SUCCESS!");
    testClient.stop();
}
else
{
    Serial0.println("TELEGRAM HTTPS TEST: FAILED!");
}


  Serial0.println("WIFI CONNECTED!");

  Serial0.print("IP: ");
  Serial0.println(WiFi.localIP());


  // ==========================================================
  // CAMERA
  // ==========================================================

  if (!initCamera())
  {
    Serial0.println("CAMERA INITIALIZATION FAILED!");

    while (true)
    {
      delay(1000);
    }
  }


  // ==========================================================
  // READY
  // ==========================================================

  Serial0.println();
  Serial0.println("========================================");
  Serial0.println("ESP32-S3 READY");
  Serial0.println("WAITING FOR ARDUINO...");
  Serial0.println("========================================");
}


// ============================================================
// LOOP
// ============================================================

void loop()
{
  static bool previousTrigger = LOW;

  bool currentTrigger = digitalRead(CAM_TRIGGER);


  // Detect LOW -> HIGH transition

  if (
    currentTrigger == HIGH &&
    previousTrigger == LOW
  )
  {
    Serial0.println();
    Serial0.println(">>> ARDUINO TRIGGER DETECTED <<<");

    captureAndSendPhoto();
  }


  previousTrigger = currentTrigger;


  delay(10);
}