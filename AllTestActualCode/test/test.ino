void setup() {
  Serial.begin(115200);
  delay(2000);

  Serial.println("ESP32-CAM Started!");
}

void loop() {
  Serial.println("Running...");
  delay(1000);
}