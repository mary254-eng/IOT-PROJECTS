
#include <Servo.h>

// =================================
// MOTOR DRIVER CONNECTIONS
// =================================

#define ENA 3
#define ENB 9

#define IN1 4
#define IN2 5
#define IN3 6
#define IN4 8

// =================================
// ULTRASONIC SENSOR CONNECTIONS
// =================================

#define TRIG 7
#define ECHO 10

// =================================
// SERVO CONNECTION
// =================================

#define SERVO_PIN 11

Servo scanner;

// =================================
// ROBOT SETTINGS
// =================================

int motorSpeed = 180;
int obstacleDistance = 25;

int leftDistance;
int rightDistance;
int frontDistance;

// =================================
// ULTRASONIC DISTANCE FUNCTION
// =================================

int getDistance() {

  digitalWrite(TRIG, LOW);
  delayMicroseconds(2);

  digitalWrite(TRIG, HIGH);
  delayMicroseconds(10);

  digitalWrite(TRIG, LOW);

  long duration = pulseIn(ECHO, HIGH, 30000);

  if (duration == 0) {
    return 300;
  }

  int distance = duration * 0.0343 / 2;

  return distance;
}

// =================================
// STOP MOTORS
// =================================

void stopMotors() {

  analogWrite(ENA, 0);
  analogWrite(ENB, 0);

  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);

  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
}

// =================================
// MOVE FORWARD
// =================================

void moveForward() {

  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);

  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);

  analogWrite(ENA, motorSpeed);
  analogWrite(ENB, motorSpeed);
}

// =================================
// MOVE BACKWARD
// =================================

void moveBackward() {

  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);

  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);

  analogWrite(ENA, motorSpeed);
  analogWrite(ENB, motorSpeed);
}

// =================================
// TURN LEFT
// =================================

void turnLeft() {

  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);

  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);

  analogWrite(ENA, motorSpeed);
  analogWrite(ENB, motorSpeed);
}

// =================================
// TURN RIGHT
// =================================

void turnRight() {

  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);

  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);

  analogWrite(ENA, motorSpeed);
  analogWrite(ENB, motorSpeed);
}

// =================================
// OBSTACLE AVOIDANCE
// =================================

void avoidObstacle() {

  stopMotors();
  delay(300);

  Serial.println("Scanning left...");

  // Look left
  scanner.write(150);
  delay(700);

  leftDistance = getDistance();

  Serial.print("Left distance: ");
  Serial.println(leftDistance);

  // Look right
  Serial.println("Scanning right...");

  scanner.write(30);
  delay(700);

  rightDistance = getDistance();

  Serial.print("Right distance: ");
  Serial.println(rightDistance);

  // Return to centre
  scanner.write(90);
  delay(400);

  // Reverse slightly
  moveBackward();
  delay(400);

  stopMotors();
  delay(200);

  // Choose direction with more space

  if (leftDistance > rightDistance &&
      leftDistance > obstacleDistance) {

    Serial.println("Turning LEFT");

    turnLeft();
    delay(550);

  }

  else if (rightDistance > obstacleDistance) {

    Serial.println("Turning RIGHT");

    turnRight();
    delay(550);

  }

  else {

    Serial.println("Both sides blocked!");

    moveBackward();
    delay(800);

    turnRight();
    delay(900);
  }

  stopMotors();
  delay(200);
}

// =================================
// SETUP
// =================================

void setup() {

  Serial.begin(9600);

  pinMode(ENA, OUTPUT);
  pinMode(ENB, OUTPUT);

  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);

  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);

  pinMode(TRIG, OUTPUT);
  pinMode(ECHO, INPUT);

  scanner.attach(SERVO_PIN);

  scanner.write(90);

  stopMotors();

  delay(1000);

  Serial.println("========================");
  Serial.println("OBSTACLE AVOIDANCE ROBOT");
  Serial.println("SYSTEM READY");
  Serial.println("========================");
}

// =================================
// MAIN LOOP
// =================================

void loop() {

  scanner.write(90);

  frontDistance = getDistance();

  Serial.print("Front distance: ");
  Serial.print(frontDistance);
  Serial.println(" cm");

  if (frontDistance > obstacleDistance) {

    moveForward();

  }

  else {

    Serial.println("OBSTACLE DETECTED!");

    avoidObstacle();

  }

  delay(50);
}
