const int ena = 3;
const int in1 = 4;
const int in2 = 5;

const int enb = 9;
const int in3 = 6;
const int in4 = 8;

void stopMotors() {
  digitalWrite(ena, LOW);
  digitalWrite(enb, LOW);
}

void drive(bool forward) {
  digitalWrite(in1, forward ? HIGH : LOW);
  digitalWrite(in2, forward ? LOW : HIGH);
  digitalWrite(in3, forward ? HIGH : LOW);
  digitalWrite(in4, forward ? LOW : HIGH);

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

  delay(2000);  // Give yourself time to step back.

  drive(true);
  delay(3000);
  stopMotors();

  delay(1000);  // Pause before reversing.

  drive(false);
  delay(3000);
  stopMotors();
}

void loop() {
  // Press RESET to repeat the test.
}
