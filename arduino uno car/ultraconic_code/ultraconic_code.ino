
#define ENA 3
#define IN1 4
#define IN2 5
#define IN3 6
#define IN4 8
#define ENB 9

#define TRIG 7
#define ECHO 10

int motorSpeed = 160;
int obstacleDistance = 25;

float getDistance() {
  digitalWrite(TRIG, LOW);
  delayMicroseconds(2);

  digitalWrite(TRIG, HIGH);
  delayMicroseconds(10);

  digitalWrite(TRIG, LOW);

  unsigned long duration = pulseIn(ECHO, HIGH, 30000);

  if (duration == 0) {
    return -1; // No valid echo
  }

  return duration * 0.0343 / 2;
}

void stopCar() {
  analogWrite(ENA, 0);
  analogWrite(ENB, 0);
}

void moveForward() {
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);

  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);

  analogWrite(ENA, motorSpeed);
  analogWrite(ENB, motorSpeed);
}

void moveBackward() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);

  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);

  analogWrite(ENA, motorSpeed);
  analogWrite(ENB, motorSpeed);
}

void turnRight() {
  // Left motor forward, right motor backward
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);

  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);

  analogWrite(ENA, motorSpeed);
  analogWrite(ENB, motorSpeed);
}

void avoidObstacle() {
  Serial.println("Obstacle detected!");

  stopCar();
  delay(300);

  Serial.println("Reversing...");
  moveBackward();
  delay(400);

  stopCar();
  delay(200);

  Serial.println("Turning right...");
  turnRight();
  delay(500);

  stopCar();
  delay(200);
}

void setup() {
  Serial.begin(9600);

  pinMode(ENA, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  pinMode(ENB, OUTPUT);

  pinMode(TRIG, OUTPUT);
  pinMode(ECHO, INPUT);

  stopCar();

  Serial.println("Obstacle avoidance robot ready!");
}

void loop() {
  float distance = getDistance();

  Serial.print("Distance: ");
  Serial.print(distance);
  Serial.println(" cm");

  // Never drive forward on an invalid sensor reading
  if (distance < 0) {
    stopCar();
    Serial.println("Sensor error! Car stopped.");
    delay(200);
    return;
  }

  if (distance <= obstacleDistance) {
    stopCar();
    avoidObstacle();
  } else {
    moveForward();
  }

  delay(100);
}
