const int ena = 3;
const int in1 = 4;
const int in2 = 5;

const int enb = 9;
const int in3 = 6;
const int in4 = 8;

void setup() {
  pinMode(ena, OUTPUT);
  pinMode(enb, OUTPUT);
  digitalWrite(ena, LOW);
  digitalWrite(enb, LOW);

  pinMode(in1, OUTPUT);
  pinMode(in2, OUTPUT);
  pinMode(in3, OUTPUT);
  pinMode(in4, OUTPUT);

  digitalWrite(in1, HIGH);
  digitalWrite(in2, LOW);
  digitalWrite(in3, HIGH);
  digitalWrite(in4, LOW);

  delay(2000);

  digitalWrite(ena, HIGH);
  digitalWrite(enb, HIGH);
  delay(3000);

  digitalWrite(ena, LOW);
  digitalWrite(enb, LOW);
}

void loop() {
}
