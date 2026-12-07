// Left motors on OUT1 and OUT2
const int ena = 3;
const int in1 = 4;
const int in2 = 5;

// Right motors on OUT3 and OUT4
const int enb = 9;
const int in3 = 6;
const int in4 = 8;

const unsigned long driveTime = 3000;
const unsigned long spinTime = 1000;
const unsigned long pauseTime = 1000;

void stopMotors() {
  digitalWrite(ena, LOW);
  digitalWrite(enb, LOW);
}

void drive(bool leftForward, bool rightForward) {
  digitalWrite(in1, leftForward ? HIGH : LOW);
  digitalWrite(in2, leftForward ? LOW : HIGH);
  digitalWrite(in3, rightForward ? HIGH : LOW);
  digitalWrite(in4, rightForward ? LOW : HIGH);

  digitalWrite(ena, HIGH);
  digitalWrite(enb, HIGH);
}

void setup() {
  pinMode(ena, OUTPUT);
  pinMode(enb, OUTPUT);
  stopMotors();

  pinMode(in1, OUTPUT);
  pinMode(in2, OUTPUT);
  pinMode(in3, OUTPUT);
  pinMode(in4, OUTPUT);

  delay(2000);  // Wait before moving.

  drive(true, true);    // Forward
  delay(driveTime);
  stopMotors();
  delay(pauseTime);

  drive(false, false);  // Backward
  delay(driveTime);
  stopMotors();
  delay(pauseTime);

  drive(true, false);   // Spin right: left forward, right backward
  delay(spinTime);
  stopMotors();
  delay(pauseTime);

  drive(false, true);   // Spin left: left backward, right forward
  delay(spinTime);
  stopMotors();
}

void loop() {
  // The car stays stopped until you press RESET.
}
