
#include <Servo.h>

#define TRIG 7
#define ECHO 10
#define SERVO_PIN 11

Servo scanner;

float readDistance() {
  digitalWrite(TRIG, LOW);
  delayMicroseconds(3);

  digitalWrite(TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG, LOW);

  long duration = pulseIn(ECHO, HIGH, 30000);

  if (duration == 0) return 0;

  return duration * 0.0343 / 2;
}

float scanDistance(int angle) {
  scanner.write(angle);
  delay(800);

  float readings[3];

  for (int i = 0; i < 3; i++) {
    readings[i] = readDistance();
    delay(100);
  }

  // Sort readings
  for (int i = 0; i < 2; i++) {
    for (int j = i + 1; j < 3; j++) {
      if (readings[i] > readings[j]) {
        float temp = readings[i];
        readings[i] = readings[j];
        readings[j] = temp;
      }
    }
  }

  return readings[1];
}

void setup() {
  Serial.begin(9600);

  pinMode(TRIG, OUTPUT);
  pinMode(ECHO, INPUT);

  scanner.attach(SERVO_PIN);
  scanner.write(90);
}

void loop() {
  float left = scanDistance(30);
  float center = scanDistance(90);
  float right = scanDistance(150);

  Serial.println("--- SCAN RESULTS ---");

  Serial.print("LEFT: ");
  Serial.println(left);

  Serial.print("CENTER: ");
  Serial.println(center);

  Serial.print("RIGHT: ");
  Serial.println(right);

  delay(1000);
}
