// ================= MOTOR PINS =================
int ENA = 13;
int IN1 = 12;
int IN2 = 14;

int IN3 = 27;
int IN4 = 26;
int ENB = 25;

// ================= ULTRASONIC =================
int TRIG = 19;
int ECHO = 18;

// ================= SERVO =================
int SERVO_PIN = 4;

// ================= IR SENSORS =================
int LEFT_IR  = 33;
int RIGHT_IR = 32;

// ================= SETTINGS =================
int obstacleDistance = 25;   // cm
int motorSpeed = 200;


// =====================================================
// SETUP
// =====================================================

void setup() {

  Serial.begin(115200);

  // Motor pins
  pinMode(ENA, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);

  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  pinMode(ENB, OUTPUT);

  // Ultrasonic
  pinMode(TRIG, OUTPUT);
  pinMode(ECHO, INPUT);

  // Servo
  pinMode(SERVO_PIN, OUTPUT);

  // IR sensors
  pinMode(LEFT_IR, INPUT);
  pinMode(RIGHT_IR, INPUT);

  // Motor speed
  analogWrite(ENA, motorSpeed);
  analogWrite(ENB, motorSpeed);

  // Servo starts facing forward
  moveServo(90);

  delay(1000);
}


// =====================================================
// MAIN LOOP
// =====================================================

void loop() {

  // Read ultrasonic
  long frontDistance = getDistance();

  // Read IR sensors
  int leftIR = digitalRead(LEFT_IR);
  int rightIR = digitalRead(RIGHT_IR);

  // Most IR obstacle sensors:
  // LOW  = obstacle
  // HIGH = clear

  bool leftObstacle = (leftIR == LOW);
  bool rightObstacle = (rightIR == LOW);

  // Serial monitor
  Serial.print("Front: ");
  Serial.print(frontDistance);
  Serial.print(" cm   ");

  Serial.print("Left IR: ");
  Serial.print(leftObstacle ? "BLOCKED" : "CLEAR");

  Serial.print("   Right IR: ");
  Serial.println(rightObstacle ? "BLOCKED" : "CLEAR");


  // =====================================================
  // CASE 1: NOTHING DETECTED
  // =====================================================

  if (frontDistance > obstacleDistance &&
      !leftObstacle &&
      !rightObstacle) {

    moveForward();
  }


  // =====================================================
  // CASE 2: LEFT SIDE BLOCKED
  // =====================================================

  else if (leftObstacle &&
           !rightObstacle &&
           frontDistance > obstacleDistance) {

    Serial.println("Left obstacle -> turning RIGHT");

    stopRobot();
    delay(100);

    turnRight();
    delay(300);

    stopRobot();
    delay(100);
  }


  // =====================================================
  // CASE 3: RIGHT SIDE BLOCKED
  // =====================================================

  else if (rightObstacle &&
           !leftObstacle &&
           frontDistance > obstacleDistance) {

    Serial.println("Right obstacle -> turning LEFT");

    stopRobot();
    delay(100);

    turnLeft();
    delay(300);

    stopRobot();
    delay(100);
  }


  // =====================================================
  // CASE 4:
  // FRONT OBSTACLE OR BOTH IR SENSORS DETECT OBSTACLE
  // =====================================================

  else {

    Serial.println("Obstacle ahead -> scanning");

    stopRobot();
    delay(300);

    // Reverse slightly
    moveReverse();
    delay(400);

    stopRobot();
    delay(200);


    // ================= LOOK LEFT =================

    moveServo(150);
    delay(200);

    long leftDistance = getDistance();

    Serial.print("Scan LEFT: ");
    Serial.print(leftDistance);
    Serial.println(" cm");


    // ================= LOOK RIGHT =================

    moveServo(30);
    delay(200);

    long rightDistance = getDistance();

    Serial.print("Scan RIGHT: ");
    Serial.print(rightDistance);
    Serial.println(" cm");


    // ================= FACE FORWARD =================

    moveServo(90);
    delay(200);


    // =====================================================
    // USE IR + ULTRASONIC TO DECIDE
    // =====================================================

    leftIR = digitalRead(LEFT_IR);
    rightIR = digitalRead(RIGHT_IR);

    leftObstacle = (leftIR == LOW);
    rightObstacle = (rightIR == LOW);


    // Left side physically blocked
    if (leftObstacle && !rightObstacle) {

      Serial.println("Left blocked -> TURN RIGHT");

      turnRight();
      delay(500);
    }


    // Right side physically blocked
    else if (rightObstacle && !leftObstacle) {

      Serial.println("Right blocked -> TURN LEFT");

      turnLeft();
      delay(500);
    }


    // Otherwise compare ultrasonic distances
    else if (leftDistance > rightDistance) {

      Serial.println("More space LEFT -> TURN LEFT");

      turnLeft();
      delay(500);
    }


    else {

      Serial.println("More space RIGHT -> TURN RIGHT");

      turnRight();
      delay(500);
    }


    stopRobot();
    delay(100);
  }
}


// =====================================================
// SERVO WITHOUT LIBRARY
// =====================================================

void moveServo(int angle) {

  int pulseWidth = map(angle, 0, 180, 500, 2500);

  for (int i = 0; i < 20; i++) {

    digitalWrite(SERVO_PIN, HIGH);

    delayMicroseconds(pulseWidth);

    digitalWrite(SERVO_PIN, LOW);

    delayMicroseconds(20000 - pulseWidth);
  }
}


// =====================================================
// ULTRASONIC
// =====================================================

long getDistance() {

  digitalWrite(TRIG, LOW);
  delayMicroseconds(2);

  digitalWrite(TRIG, HIGH);
  delayMicroseconds(10);

  digitalWrite(TRIG, LOW);

  long duration = pulseIn(ECHO, HIGH, 30000);

  if (duration == 0) {
    return 400;
  }

  long distance = duration * 0.0343 / 2;

  return distance;
}


// =====================================================
// FORWARD
// =====================================================

void moveForward() {

  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);

  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
}


// =====================================================
// REVERSE
// =====================================================

void moveReverse() {

  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);

  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
}


// =====================================================
// STOP
// =====================================================

void stopRobot() {

  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);

  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
}


// =====================================================
// TURN LEFT
// =====================================================

void turnLeft() {

  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);

  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
}


// =====================================================
// TURN RIGHT
// =====================================================

void turnRight() {

  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);

  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
}
