#include <ESP32Servo.h>

Servo scanServo;

#define SERVO_PIN 5

void setup() {
  Serial.begin(9600);
  Serial.println("Smooth Servo Sweep Test Started");
  
  scanServo.attach(SERVO_PIN, 500, 2500);  // Better accuracy with min/max pulse
  
  // Start at 90°
  scanServo.write(90);
  delay(1000);
  Serial.println("Starting smooth sweep...");
}

void loop() {
  // Sweep from 90° to 0° slowly
  Serial.println("Sweeping from 90° to 0°");
  for (int pos = 90; pos >= 0; pos -= 1) {
    scanServo.write(pos);
    delay(20);        // Change this value to control speed (higher = slower)
  }
  
  delay(500);  // Pause at 0°

  // Sweep from 0° to 90° slowly
  Serial.println("Sweeping from 0° to 90°");
  for (int pos = 0; pos <= 90; pos += 1) {
    scanServo.write(pos);
    delay(20);        // Change this value to control speed
  }
  
  delay(500);  // Pause at 90°
}