  #include "esp_camera.h"
  #include <WiFi.h>
  #include <WiFiClientSecure.h>

  // ============================================================
  // WIFI
  // ============================================================

  const char* ssid = "Virinchi_College";  
  const char* password = "Virinchi#2083";  

  #define BOT_TOKEN "9058719942:AAF9hAu4PasU9T21gM-XEtalzIhvR-D2cfU" 
  #define CHAT_ID "5941724625"

  // ===========================================    =================
  // CAMERA PINS - ESP32-S3-CAM
  // DO NOT CHANGE THESE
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

      // Initialize every configuration field to zero
      camera_config_t config = {};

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
  // SEND PHOTO DIRECTLY TO TELEGRAM
  // ============================================================

  bool sendPhotoToTelegram(camera_fb_t* fb)
  {
    WiFiClientSecure client;

    // We are using HTTPS but not certificate verification
    client.setInsecure();

    Serial.println();
    Serial.println("PHOTO UPLOAD: Creating HTTPS connection...");
    Serial.println("PHOTO UPLOAD: Connecting to api.telegram.org...");

    if (!client.connect("api.telegram.org", 443))
    {
      Serial.println("ERROR: Could not connect to Telegram!");

      return false;
    }

    Serial.println("PHOTO UPLOAD: HTTPS CONNECTED!");


    // ==========================================================
    // MULTIPART BOUNDARY
    // ==========================================================

    String boundary = "ESP32S3CameraBoundary";


    // ==========================================================
    // CHAT ID PART
    // ==========================================================

    String part1 =
      "--" + boundary + "\r\n"
      "Content-Disposition: form-data; name=\"chat_id\"\r\n\r\n" +
      String(CHAT_ID) +
      "\r\n";


    // ==========================================================
    // PHOTO HEADER
    // ==========================================================

    String part2 =
      "--" + boundary + "\r\n"
      "Content-Disposition: form-data; name=\"photo\"; filename=\"photo.jpg\"\r\n"
      "Content-Type: image/jpeg\r\n\r\n";


    // ==========================================================
    // FINAL BOUNDARY
    // ==========================================================

    String ending =
      "\r\n--" + boundary + "--\r\n";


    // ==========================================================
    // CALCULATE TOTAL REQUEST SIZE
    // ==========================================================

    size_t totalLength =
      part1.length() +
      part2.length() +
      fb->len +
      ending.length();


    Serial.println();
    Serial.println("PHOTO UPLOAD: Preparing HTTP request...");

    Serial.print("JPEG size: ");
    Serial.println(fb->len);

    Serial.print("Total request size: ");
    Serial.println(totalLength);


    // ==========================================================
    // HTTP REQUEST
    // ==========================================================

    client.print(
      "POST /bot" + String(BOT_TOKEN) + "/sendPhoto HTTP/1.1\r\n"
    );

    client.println("Host: api.telegram.org");

    client.println(
      "Content-Type: multipart/form-data; boundary=" + boundary
    );

    client.println(
      "Content-Length: " + String(totalLength)
    );

    client.println("Connection: close");

    client.println();


    // ==========================================================
    // SEND CHAT ID
    // ==========================================================

    Serial.println("PHOTO UPLOAD: Sending chat ID...");

    client.print(part1);


    // ==========================================================
    // SEND PHOTO HEADER
    // ==========================================================

    Serial.println("PHOTO UPLOAD: Sending photo header...");

    client.print(part2);


    // ==========================================================
    // SEND JPEG IN 512-BYTE CHUNKS
    // ==========================================================


  Serial.println("PHOTO UPLOAD: Sending JPEG...");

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
              Serial.println("ERROR: Connection lost during JPEG upload!");
              Serial.print("Bytes successfully sent: ");
              Serial.println(offset + chunkWritten);

              client.stop();
              return false;
          }

          size_t written = client.write(
              fb->buf + offset + chunkWritten,
              currentChunk - chunkWritten
          );

          if (written == 0)
          {
              Serial.println("WARNING: Write returned zero. Retrying...");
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

  Serial.println("PHOTO UPLOAD: JPEG COMPLETELY SENT!");



    // ==========================================================
    // SEND FINAL BOUNDARY
    // ==========================================================

    Serial.println("PHOTO UPLOAD: Sending final boundary...");

    client.print(ending);


    // ==========================================================
    // WAIT FOR TELEGRAM RESPONSE
    // ==========================================================

    Serial.println("PHOTO UPLOAD: Waiting for Telegram response...");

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


    // ==========================================================
    // READ TELEGRAM RESPONSE
    // ==========================================================

    Serial.println();
    Serial.println("========================================");
    Serial.println("TELEGRAM HTTP RESPONSE");
    Serial.println("========================================");


    String response = "";

    while (client.available())
    {
      char c = client.read();

      response += c;

      Serial.print(c);
    }


    Serial.println();
    Serial.println("========================================");


    client.stop();


    // ==========================================================
    // CHECK RESULT
    // ==========================================================

    if (response.indexOf("\"ok\":true") >= 0)
    {
      Serial.println("SUCCESS: TELEGRAM ACCEPTED PHOTO!");

      return true;
    }


    Serial.println("FAILED: TELEGRAM DID NOT ACCEPT PHOTO!");

    return false;
  }



  void testTelegramConnection()
  {
      Serial.println("\n========== TELEGRAM CONNECTION TEST ==========");

      // TEST 1: DNS
      IPAddress telegramIP;

      Serial.println("\nTEST 1: DNS RESOLUTION");

      if (WiFi.hostByName("api.telegram.org", telegramIP))
      {
          Serial.print("DNS SUCCESS! Telegram IP: ");
          Serial.println(telegramIP);
      }
      else
      {
          Serial.println("DNS FAILED!");
          return;
      }

      // TEST 2: TCP CONNECTION
      Serial.println("\nTEST 2: TCP CONNECTION");

      WiFiClient tcpClient;

      if (tcpClient.connect(telegramIP, 443))
      {
          Serial.println("TCP CONNECTION SUCCESS!");
          tcpClient.stop();
      }
      else
      {
          Serial.println("TCP CONNECTION FAILED!");
          return;
      }

      // TEST 3: HTTPS CONNECTION
      Serial.println("\nTEST 3: HTTPS CONNECTION");

      WiFiClientSecure secureClient;
      secureClient.setInsecure();

      if (secureClient.connect("api.telegram.org", 443))
      {
          Serial.println("HTTPS CONNECTION SUCCESS!");
          secureClient.stop();
      }
      else
      {
          Serial.println("HTTPS CONNECTION FAILED!");
      }

      Serial.println("\n========== TEST COMPLETED ==========");
  }




void sendBotOnlineMessage()
{
    WiFiClientSecure client;
    client.setInsecure();
    client.setTimeout(15000);

    Serial.println("\nSENDING BOT ONLINE MESSAGE...");

    if (!client.connect("api.telegram.org", 443))
    {
        Serial.println("HTTPS CONNECTION FAILED!");
        return;
    }

    String request =
        "GET /bot" + String(BOT_TOKEN) +
        "/sendMessage?chat_id=" + String(CHAT_ID) +
        "&text=Bot%20is%20online HTTP/1.1\r\n"
        "Host: api.telegram.org\r\n"
        "Connection: close\r\n"
        "\r\n";

    client.print(request);

    unsigned long start = millis();

    while (millis() - start < 15000)
    {
        while (client.available())
        {
            Serial.write(client.read());
        }

        if (!client.connected() && !client.available())
        {
            break;
        }

        delay(10);
    }

    client.stop();

    Serial.println("\nMESSAGE TEST FINISHED!");
}











  void testTelegramAPI()
  {
      Serial.println("\n========== BOT API TEST ==========");

      WiFiClientSecure client;
      client.setInsecure();
      client.setTimeout(20000);

      if (!client.connect("api.telegram.org", 443))
      {
          Serial.println("HTTPS CONNECTION FAILED!");
          return;
      }

      Serial.println("HTTPS CONNECTED!");

      String request =
          "GET /bot" + String(BOT_TOKEN) + "/getMe HTTP/1.1\r\n"
          "Host: api.telegram.org\r\n"
          "User-Agent: ESP32-S3\r\n"
          "Connection: close\r\n"
          "\r\n";

      Serial.println("Sending getMe request...");

      client.print(request);

      unsigned long start = millis();
      bool received = false;

      while (millis() - start < 20000)
      {
          while (client.available())
          {
              String line = client.readStringUntil('\n');
              Serial.println(line);
              received = true;
              start = millis();
          }

          if (!client.connected() && !client.available())
          {
              break;
          }

          delay(10);
      }

      if (!received)
      {
          Serial.println("NO RESPONSE FROM BOT API!");
      }

      client.stop();

      Serial.println("========== TEST FINISHED ==========");
  }
    









  // ============================================================
  // SETUP
  // ============================================================

  void setup()
  {
    Serial.begin(115200);

    delay(3000);


    Serial.println();
    Serial.println("========================================");
    Serial.println("ESP32-S3 CAMERA + TELEGRAM TEST");
    Serial.println("========================================");


    // ==========================================================
    // STEP 1 - CHECK PSRAM
    // ==========================================================

    Serial.println();
    Serial.println("STEP 1: CHECKING PSRAM");

    Serial.print("PSRAM size: ");
    Serial.println(ESP.getPsramSize());

    Serial.print("Free PSRAM: ");
    Serial.println(ESP.getFreePsram());

    Serial.print("Free heap: ");
    Serial.println(ESP.getFreeHeap());


    if (!psramFound())
    {
      Serial.println("PSRAM NOT FOUND!");

      Serial.println("STOPPING.");

      while (true)
      {
        delay(1000);
      }
    }


    Serial.println("PSRAM FOUND!");


    // ==========================================================
    // STEP 2 - CAMERA
    // ==========================================================

    Serial.println();
    Serial.println("STEP 2: CAMERA");


    if (!initCamera())
    {
      Serial.println("STOPPING: CAMERA FAILED!");

      while (true)
      {
        delay(1000);
      }
    }


    Serial.println("CAMERA WORKING!");


    // ==========================================================
    // STEP 3 - WIFI
    // ==========================================================

    Serial.println();
    Serial.println("STEP 3: WIFI");


    WiFi.mode(WIFI_STA);

    WiFi.begin(ssid, password);


    Serial.print("Connecting");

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
    testTelegramAPI();
    sendBotOnlineMessage();

    Serial.print("IP: ");

    Serial.println(WiFi.localIP());
    testTelegramConnection();

    // ==========================================================
    // STEP 4 - CAPTURE PHOTO
    // ==========================================================

    Serial.println();
    Serial.println("STEP 4: CAPTURING PHOTO");


    delay(1000);


    camera_fb_t* fb = esp_camera_fb_get();


    if (!fb)
    {
      Serial.println("PHOTO CAPTURE FAILED!");

      while (true)
      {
        delay(1000);
      }
    }


    Serial.println("PHOTO CAPTURE SUCCESS!");


    Serial.print("Width: ");
    Serial.println(fb->width);


    Serial.print("Height: ");
    Serial.println(fb->height);


    Serial.print("JPEG size: ");
    Serial.print(fb->len);
    Serial.println(" bytes");


    // ==========================================================
    // STEP 5 - SEND PHOTO TO TELEGRAM
    // ==========================================================

    Serial.println();
    Serial.println("STEP 5: SENDING PHOTO TO TELEGRAM");


    bool success = sendPhotoToTelegram(fb);


    // ==========================================================
    // STEP 6 - RETURN CAMERA BUFFER
    // ==========================================================

    Serial.println();
    Serial.println("STEP 6: RETURNING CAMERA BUFFER");


    esp_camera_fb_return(fb);

    fb = nullptr;


    Serial.println("CAMERA BUFFER RETURNED!");


    // ==========================================================
    // FINAL RESULT
    // ==========================================================

    Serial.println();

    Serial.println("========================================");


    if (success)
    {
      Serial.println("FINAL RESULT: PHOTO SENT SUCCESSFULLY!");
    }
    else
    {
      Serial.println("FINAL RESULT: PHOTO SEND FAILED!");
    }


    Serial.println("========================================");

    Serial.println("TEST FINISHED.");






  }


  // ============================================================
  // LOOP
  // ============================================================

  void loop()
  {
    delay(1000);
  }