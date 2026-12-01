#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <UniversalTelegramBot.h>

// ================================
// Wi-Fi
// ================================

const char* ssid = "Virinchi_College";
const char* password = "Virinchi#2083";

// ================================
// Telegram
// ================================

#define BOT_TOKEN "8604520774:AAERLs1QXxumDgChnZJNkjTRc9PGBLmcsFc"
#define CHAT_ID "5941724625"

WiFiClientSecure client;
UniversalTelegramBot bot(BOT_TOKEN, client);

void setup() {

  Serial0.begin(115200);
  delay(2000);

  Serial0.println();
  Serial0.println("================================");
  Serial0.println("ESP32-S3 TELEGRAM TEST");
  Serial0.println("================================");

  // ================================
  // Connect Wi-Fi
  // ================================

  Serial0.println("Connecting to Wi-Fi...");

  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {

    delay(500);
    Serial0.print(".");
  }

  Serial0.println();
  Serial0.println("✅ Wi-Fi connected!");

  Serial0.print("IP Address: ");
  Serial0.println(WiFi.localIP());

  // ================================
  // Secure Telegram connection
  // ================================

  client.setInsecure();

  Serial0.println();
  Serial0.println("Connecting to Telegram...");

  bool result = bot.sendMessage(
    CHAT_ID,
    "🤖 ESP32-S3 Telegram test successful!",
    ""
  );

  if (result) {

    Serial0.println("✅ Telegram message sent successfully!");

  } else {

    Serial0.println("❌ Telegram message failed!");
  }
}

void loop() {

  delay(5000);
}