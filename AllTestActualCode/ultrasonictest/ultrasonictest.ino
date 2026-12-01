// ================= ULTRASONIC PINS =================

#define TRIG A0
#define ECHO A1

long duration;
int distance;

// ================= SETUP =================

void setup() {

  Serial.begin(115200);

  pinMode(TRIG, OUTPUT);
  pinMode(ECHO, INPUT);

  Serial.println("Ultrasonic Sensor Ready!");
}

// ================= LOOP =================

void loop() {

  // Clear TRIG
  digitalWrite(TRIG, LOW);
  delayMicroseconds(2);

  // Send pulse
  digitalWrite(TRIG, HIGH);
  delayMicroseconds(10);

  digitalWrite(TRIG, LOW);

  // Read echo
  duration = pulseIn(ECHO, HIGH);

  // Calculate distance
  distance = duration * 0.034 / 2;

  // Print distance
  Serial.print("Distance: ");
  Serial.print(distance);
  Serial.println(" cm");

  delay(500);
}