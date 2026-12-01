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

Servo scanServo;
#define OBSTACLE_DISTANCE 60

void setup() {
  pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT); pinMode(IN4, OUTPUT);
  pinMode(IN5, OUTPUT); pinMode(IN6, OUTPUT);
  pinMode(IN7, OUTPUT); pinMode(IN8, OUTPUT);

  pinMode(TRIG, OUTPUT);
  pinMode(ECHO, INPUT);
  pinMode(PIR_PIN, INPUT);
  pinMode(BUZZER, OUTPUT);

  scanServo.attach(SERVO_PIN);
  scanServo.write(90);
  delay(2000);
}

long getDistance() {
  digitalWrite(TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG, LOW);
  long duration = pulseIn(ECHO, HIGH);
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

int scanArea() {
  for (int angle = 0; angle <= 180; angle += 30) {
    scanServo.write(angle);
    delay(300);
    long distance = getDistance();
    if (distance < OBSTACLE_DISTANCE && distance > 0) {
      return angle;
    }
  }
  scanServo.write(90);
  return -1;
}

void loop() {
  moveForward();
  delay(1500);
  stopBot();
  delay(200);

  int result = scanArea();

  if (result == -1) {
    // Nothing found
    return;
  }

  // Object found — beep once
  beep(1);
  scanServo.write(result);
  delay(300);

  // Check PIR
  int pirState = digitalRead(PIR_PIN);

  if (pirState == HIGH) {
    // Living thing — beep 3 times
    beep(3);

    // Hold position for camera later
    delay(2000);
  }

  // Turn away
  if (result < 90) {
    turnRight();
  } else {
    turnLeft();
  }
  delay(400);
  stopBot();
  delay(300);
}