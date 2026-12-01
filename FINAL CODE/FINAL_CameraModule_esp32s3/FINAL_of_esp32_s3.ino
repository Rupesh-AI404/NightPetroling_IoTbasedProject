
#include "esp_camera.h"
#include <WiFi.h>
#include <WiFiClientSecure.h>

// ============================================================
// WIFI AND TELEGRAM CONFIGURATION
// Enter your credentials locally.
// Do not share your bot token or Wi-Fi password.
// ============================================================

  const char* ssid = "Virinchi_College";  
  const char* password = "Virinchi#2083";  

  #define BOT_TOKEN "9058719942:AAF9hAu4PasU9T21gM-XEtalzIhvR-D2cfU" 
  #define CHAT_ID "5941724625"

// ============================================================
// ARDUINO TRIGGER INPUT
// Arduino D7 -> ESP32-S3 GPIO14
// Use a 5V-to-3.3V level converter.
// ============================================================

#define CAMERA_TRIGGER_PIN 14

bool triggerHandled = false;

// ============================================================
// CAMERA PINS - DO NOT CHANGE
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
    Serial.println("Initializing camera...");

    camera_config_t config = {};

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

    config.frame_size = FRAMESIZE_QQVGA;
    config.jpeg_quality = 20;

    config.fb_count = 1;
    config.fb_location = CAMERA_FB_IN_PSRAM;
    config.grab_mode = CAMERA_GRAB_WHEN_EMPTY;

    esp_err_t err = esp_camera_init(&config);

    if (err != ESP_OK)
    {
        Serial.print("CAMERA INIT FAILED: 0x");
        Serial.println(err, HEX);
        return false;
    }

    Serial.println("CAMERA INITIALIZED SUCCESSFULLY!");
    return true;
}

// ============================================================
// SEND PHOTO TO TELEGRAM
// Preserved from your previously tested implementation.
// ============================================================

bool sendPhotoToTelegram(camera_fb_t* fb)
{
    WiFiClientSecure client;

    client.setInsecure();

    Serial.println();
    Serial.println("PHOTO UPLOAD: Connecting to Telegram...");

    if (!client.connect("api.telegram.org", 443))
    {
        Serial.println("ERROR: Could not connect to Telegram!");
        return false;
    }

    Serial.println("HTTPS CONNECTED!");

    String boundary = "ESP32S3CameraBoundary";

    String part1 =
        "--" + boundary + "\r\n"
        "Content-Disposition: form-data; name=\"chat_id\"\r\n\r\n" +
        String(CHAT_ID) + "\r\n";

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

    Serial.print("JPEG size: ");
    Serial.println(fb->len);

    client.print(
        "POST /bot" + String(BOT_TOKEN) +
        "/sendPhoto HTTP/1.1\r\n"
    );

    client.println("Host: api.telegram.org");

    client.println(
        "Content-Type: multipart/form-data; boundary=" + boundary
    );

    client.println("Content-Length: " + String(totalLength));
    client.println("Connection: close");
    client.println();

    client.print(part1);
    client.print(part2);

    Serial.println("Sending JPEG...");

    size_t offset = 0;
    const size_t chunkSize = 256;

    while (offset < fb->len)
    {
        size_t currentChunk = min(chunkSize, fb->len - offset);
        size_t chunkWritten = 0;

        while (chunkWritten < currentChunk)
        {
            if (!client.connected())
            {
                Serial.println("ERROR: Connection lost during upload!");
                client.stop();
                return false;
            }

            size_t written = client.write(
                fb->buf + offset + chunkWritten,
                currentChunk - chunkWritten
            );

            if (written == 0)
            {
                delay(100);
                continue;
            }

            chunkWritten += written;
        }

        offset += currentChunk;

        Serial.print("Sent: ");
        Serial.print(offset);
        Serial.print(" / ");
        Serial.println(fb->len);

        delay(10);
    }

    Serial.println("JPEG COMPLETELY SENT!");

    client.print(ending);

    Serial.println("Waiting for Telegram response...");

    unsigned long timeout = millis();

    while (!client.available())
    {
        if (millis() - timeout > 15000)
        {
            Serial.println("ERROR: Telegram response timeout!");
            client.stop();
            return false;
        }

        delay(10);
    }

    String response = "";

    while (client.available())
    {
        char c = client.read();
        response += c;
        Serial.print(c);
    }

    Serial.println();

    client.stop();

    if (response.indexOf("\"ok\":true") >= 0)
    {
        Serial.println("SUCCESS: TELEGRAM ACCEPTED PHOTO!");
        return true;
    }

    Serial.println("FAILED: TELEGRAM DID NOT ACCEPT PHOTO!");
    return false;
}

// ============================================================
// CAPTURE AND SEND PHOTO
// ============================================================

void captureAndSendPhoto()
{
    Serial.println();
    Serial.println("================================");
    Serial.println("CAMERA TRIGGER RECEIVED!");
    Serial.println("================================");

    if (WiFi.status() != WL_CONNECTED)
    {
        Serial.println("ERROR: WiFi disconnected!");
        return;
    }

    Serial.println("Capturing photo...");

    camera_fb_t* fb = esp_camera_fb_get();

    if (!fb)
    {
        Serial.println("PHOTO CAPTURE FAILED!");
        return;
    }

    Serial.println("PHOTO CAPTURE SUCCESS!");

    Serial.print("Width: ");
    Serial.println(fb->width);

    Serial.print("Height: ");
    Serial.println(fb->height);

    Serial.print("JPEG size: ");
    Serial.println(fb->len);

    Serial.println("Sending photo to Telegram...");

    bool success = sendPhotoToTelegram(fb);

    esp_camera_fb_return(fb);
    fb = nullptr;

    Serial.println();

    if (success)
    {
        Serial.println("PHOTO SENT SUCCESSFULLY!");
    }
    else
    {
        Serial.println("PHOTO SENDING FAILED!");
    }

    Serial.println("Waiting for next trigger...");
}

// ============================================================
// SETUP
// ============================================================

void setup()
{
    Serial.begin(115200);
    delay(2000);

    Serial.println();
    Serial.println("================================");
    Serial.println("NIGHT PATROLLING CAMERA SYSTEM");
    Serial.println("================================");

    // STEP 1: TRIGGER INPUT

    pinMode(CAMERA_TRIGGER_PIN, INPUT_PULLDOWN);

    Serial.println("Camera trigger input initialized.");

    // STEP 2: CHECK PSRAM

    Serial.println();
    Serial.println("Checking PSRAM...");

    Serial.print("PSRAM size: ");
    Serial.println(ESP.getPsramSize());

    if (!psramFound())
    {
        Serial.println("PSRAM NOT FOUND!");

        while (true)
        {
            delay(1000);
        }
    }

    Serial.println("PSRAM FOUND!");

    // STEP 3: INITIALIZE CAMERA

    if (!initCamera())
    {
        Serial.println("CAMERA INITIALIZATION FAILED!");

        while (true)
        {
            delay(1000);
        }
    }

    Serial.println("CAMERA READY!");

    // STEP 4: CONNECT WIFI

    Serial.println();
    Serial.println("Connecting to WiFi...");

    WiFi.mode(WIFI_STA);
    WiFi.begin(ssid, password);

    int attempts = 0;

    while (WiFi.status() != WL_CONNECTED)
    {
        delay(500);
        Serial.print(".");

        attempts++;

        if (attempts >= 60)
        {
            Serial.println();
            Serial.println("WIFI CONNECTION FAILED!");

            while (true)
            {
                delay(1000);
            }
        }
    }

    Serial.println();
    Serial.println("WIFI CONNECTED!");

    Serial.print("IP Address: ");
    Serial.println(WiFi.localIP());

    // NO PHOTO IS CAPTURED DURING STARTUP.

    Serial.println();
    Serial.println("================================");
    Serial.println("SYSTEM READY!");
    Serial.println("WAITING FOR ARDUINO TRIGGER...");
    Serial.println("================================");
}

// ============================================================
// LOOP
// ============================================================

void loop()
{
    int triggerState = digitalRead(CAMERA_TRIGGER_PIN);

    // Detect one HIGH event.

    if (triggerState == HIGH && !triggerHandled)
    {
        triggerHandled = true;

        captureAndSendPhoto();
    }

    // Re-arm only after Arduino returns the signal to LOW.

    if (triggerState == LOW)
    {
        triggerHandled = false;
    }

    delay(10);
}
