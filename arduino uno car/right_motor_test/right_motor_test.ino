const int ena = 3;  // Left channel stays off
const int enb = 9;  // Right channel
const int in3 = 6;
const int in4 = 8;

void setup() {
  pinMode(ena, OUTPUT);
  pinMode(enb, OUTPUT);
  digitalWrite(ena, LOW);
  digitalWrite(enb, LOW);

  pinMode(in3, OUTPUT);
  pinMode(in4, OUTPUT);
  digitalWrite(in3, HIGH);
  digitalWrite(in4, LOW);

  delay(2000);
  digitalWrite(enb, HIGH);
  delay(3000);
  digitalWrite(enb, LOW);
}

void loop() {
}
