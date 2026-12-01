#include <Servo.h>

#define IN1 2
#define IN2 3
#define IN3 4
#define IN4 5
#define IN5 8
#define IN6 9
#define IN7 10
#define IN8 11

#define TRIG A0
#define ECHO A1
#define PIR_PIN A2
#define BUZZER A3
#define SERVO_PIN 6
#define CAM_TRIGGER 7

Servo scanServo;

// Increased stopping distance
#define STOP_DISTANCE 40

void setup() {
  Serial.begin(9600);

  pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT); pinMode(IN4, OUTPUT);
  pinMode(IN5, OUTPUT); pinMode(IN6, OUTPUT);
  pinMode(IN7, OUTPUT); pinMode(IN8, OUTPUT);

  pinMode(TRIG, OUTPUT);
  pinMode(ECHO, INPUT);
  pinMode(PIR_PIN, INPUT);
  pinMode(BUZZER, OUTPUT);
  pinMode(CAM_TRIGGER, OUTPUT);

  digitalWrite(CAM_TRIGGER, LOW);
  digitalWrite(BUZZER, LOW);

  scanServo.attach(SERVO_PIN);
  scanServo.write(90);
  delay(2000);

  Serial.println("Bot Ready!");
}

long getDistance() {
  digitalWrite(TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG, LOW);
  long duration = pulseIn(ECHO, HIGH, 30000);
  if (duration == 0) return 999;
  return duration * 0.034 / 2;
}

void moveForward() {
  digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW);
  digitalWrite(IN5, HIGH); digitalWrite(IN6, LOW);
  digitalWrite(IN7, HIGH); digitalWrite(IN8, LOW);
}

void turnRight() {
  digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW);
  digitalWrite(IN5, LOW);  digitalWrite(IN6, HIGH);
  digitalWrite(IN7, LOW);  digitalWrite(IN8, HIGH);
}

void turnLeft() {
  digitalWrite(IN1, LOW);  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW);  digitalWrite(IN4, HIGH);
  digitalWrite(IN5, HIGH); digitalWrite(IN6, LOW);
  digitalWrite(IN7, HIGH); digitalWrite(IN8, LOW);
}

void stopBot() {
  digitalWrite(IN1, LOW); digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW); digitalWrite(IN4, LOW);
  digitalWrite(IN5, LOW); digitalWrite(IN6, LOW);
  digitalWrite(IN7, LOW); digitalWrite(IN8, LOW);
}

void beep(int times) {
  for (int i = 0; i < times; i++) {
    digitalWrite(BUZZER, HIGH);
    delay(200);
    digitalWrite(BUZZER, LOW);
    delay(200);
  }
}

void triggerCamera() {
  digitalWrite(CAM_TRIGGER, HIGH);
  delay(500);
  digitalWrite(CAM_TRIGGER, LOW);
}

// Check PIR multiple times to confirm living thing
bool confirmLiving() {
  int count = 0;
  for (int i = 0; i < 5; i++) {
    if (digitalRead(PIR_PIN) == HIGH) count++;
    delay(100);
  }
  // Must trigger at least 3 out of 5 times
  Serial.print("PIR count: ");
  Serial.println(count);
  return count >= 3;
}

int findClearDirection() {
  scanServo.write(0);
  delay(400);
  long rightDist = getDistance();

  scanServo.write(180);
  delay(400);
  long leftDist = getDistance();

  scanServo.write(90);
  delay(200);

  Serial.print("Right: "); Serial.print(rightDist);
  Serial.print(" Left: "); Serial.println(leftDist);

  if (rightDist > leftDist) return 1;
  return 0;
}

void loop() {
  scanServo.write(90);
  long distance = getDistance();

  Serial.print("Distance: ");
  Serial.println(distance);

  if (distance > STOP_DISTANCE) {
    moveForward();

  } else {
    // Stop immediately
    stopBot();
    Serial.println("Object detected! Checking...");
    delay(500);

    // Confirm living thing properly
    bool living = confirmLiving();

    if (living) {
      Serial.println("LIVING THING CONFIRMED!");

      // Camera first
      triggerCamera();
      delay(500);

      // Then buzzer — only for living things
      beep(3);
      delay(3000);

    } else {
      Serial.println("Non living — turning away silently");
    }

    // Find clear path and turn
    int direction = findClearDirection();

    if (direction == 1) {
      Serial.println("Turning right...");
      turnRight();
    } else {
      Serial.println("Turning left...");
      turnLeft();
    }
    delay(500);
    stopBot();
    delay(200);
  }
}