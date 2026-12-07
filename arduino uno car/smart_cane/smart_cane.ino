#include <Arduino.h>
#include <TinyGPSPlus.h>
#include <driver/uart.h>

// ---------- CONNECTIONS ----------
constexpr int TRIG_PIN  = 13;
constexpr int ECHO_PIN  = 14;
constexpr int GPS_RX    = 15;
constexpr int GSM_RX    = 33;
constexpr int GSM_TX    = 12;
constexpr int ALERT_PIN = 2;

// Buzzer and motor use separate transistor
// base resistors connected to GPIO2.

const char PHONE_NUMBER[] = "+254759895648";

constexpr unsigned long SMS_INTERVAL = 120000; // 2 minutes
constexpr unsigned long FIRST_SMS_DELAY = 20000;
constexpr int OBSTACLE_DISTANCE = 30; // centimetres

TinyGPSPlus gps;
HardwareSerial gsm(2);
constexpr uart_port_t GPS_UART = UART_NUM_1;

int distanceCm = -1;
bool alertOn = false;

unsigned long lastDistanceCheck = 0;
unsigned long lastStatus = 0;
unsigned long lastSmsAttempt = 0;
bool firstSmsAttempt = true;

// ---------- NONBLOCKING SMS ----------
enum SmsState {
  SMS_IDLE,
  WAIT_AT,
  WAIT_SIM,
  WAIT_NETWORK,
  WAIT_TEXT_MODE,
  WAIT_PROMPT,
  WAIT_SEND_RESULT
};

SmsState smsState = SMS_IDLE;

String gsmResponse;
String gsmLine;
String smsMessage;

unsigned long commandStarted = 0;

bool freshGpsFix()
{
  return gps.location.isValid() &&
         gps.location.age() < 10000;
}

void sendCommand(const String &command, SmsState nextState)
{
  gsmResponse = "";
  commandStarted = millis();
  smsState = nextState;

  Serial.print("[SEND] ");
  Serial.println(command);
  gsm.println(command);
}

void stopSms(const char *reason)
{
  Serial.print("[SMS] ");
  Serial.println(reason);
  smsState = SMS_IDLE;
  gsmResponse = "";
}

String buildMessage()
{
  String message = "Cane update\n";

  if (distanceCm >= 0) {
    message += "Distance: ";
    message += String(distanceCm);
    message += " cm\n";
  } else {
    message += "Distance: no echo\n";
  }

  if (freshGpsFix()) {
    message += "Location:\nhttps://maps.google.com/?q=";
    message += String(gps.location.lat(), 6);
    message += ",";
    message += String(gps.location.lng(), 6);
  } else {
    message += "GPS: waiting for location fix.";
  }

  return message;
}

void readGsm()
{
  while (gsm.available()) {
    char c = (char)gsm.read();

    gsmResponse += c;
    if (gsmResponse.length() > 600) {
      gsmResponse.remove(0, gsmResponse.length() - 600);
    }

    if (c == '\n') {
      gsmLine.trim();
      if (gsmLine.length()) {
        Serial.print("[GSM] ");
        Serial.println(gsmLine);
      }
      gsmLine = "";
    } else if (c != '\r') {
      gsmLine += c;
      if (gsmLine.length() > 180) {
        gsmLine = "";
      }
    }
  }
}

void updateSms()
{
  unsigned long now = millis();

  if (smsState == SMS_IDLE) {
    bool due = firstSmsAttempt
      ? now >= FIRST_SMS_DELAY
      : now - lastSmsAttempt >= SMS_INTERVAL;

    if (due) {
      firstSmsAttempt = false;
      lastSmsAttempt = now;
      smsMessage = buildMessage();
      sendCommand("AT", WAIT_AT);
    }
    return;
  }

  if (gsmResponse.indexOf("ERROR") >= 0) {
    stopSms("Modem reported an error; check GSM output.");
    return;
  }

  unsigned long timeout =
    smsState == WAIT_SEND_RESULT ? 60000UL : 10000UL;

  if (now - commandStarted >= timeout) {
    if (smsState == WAIT_PROMPT) {
      gsm.write(27); // Cancel pending message entry
    }
    stopSms("Response timed out; check power/network.");
    return;
  }

  bool receivedOK = gsmResponse.indexOf("\r\nOK\r\n") >= 0;

  switch (smsState) {
    case WAIT_AT:
      if (receivedOK) {
        sendCommand("AT+CPIN?", WAIT_SIM);
      }
      break;

    case WAIT_SIM:
      if (receivedOK) {
        if (gsmResponse.indexOf("+CPIN: READY") >= 0) {
          sendCommand("AT+CREG?", WAIT_NETWORK);
        } else {
          stopSms("SIM is not ready. Check SIM card/PIN.");
        }
      }
      break;

    case WAIT_NETWORK:
      if (receivedOK) {
        String compact = gsmResponse;
        compact.replace(" ", "");

        bool registered =
          compact.indexOf("+CREG:0,1") >= 0 ||
          compact.indexOf("+CREG:0,5") >= 0 ||
          compact.indexOf("+CREG:1,1") >= 0 ||
          compact.indexOf("+CREG:1,5") >= 0 ||
          compact.indexOf("+CREG:2,1") >= 0 ||
          compact.indexOf("+CREG:2,5") >= 0;

        if (registered) {
          sendCommand("AT+CMGF=1", WAIT_TEXT_MODE);
        } else {
          stopSms("Not registered on network; retry in 2 minutes.");
        }
      }
      break;

    case WAIT_TEXT_MODE:
      if (receivedOK) {
        String command = "AT+CMGS=\"";
        command += PHONE_NUMBER;
        command += "\"";
        sendCommand(command, WAIT_PROMPT);
      }
      break;

    case WAIT_PROMPT:
      if (gsmResponse.indexOf('>') >= 0) {
        gsmResponse = "";
        commandStarted = now;
        smsState = WAIT_SEND_RESULT;

        gsm.print(smsMessage);
        gsm.write(26); // Ctrl+Z submits SMS
        Serial.println("[SMS] Submitting message...");
      }
      break;

    case WAIT_SEND_RESULT:
      if (gsmResponse.indexOf("+CMGS:") >= 0 && receivedOK) {
        stopSms("Modem confirmed SMS submission.");
      }
      break;

    default:
      break;
  }
}

// ---------- GPS ----------
void readGps()
{
  uint8_t data[128];
  int count;

  do {
    count = uart_read_bytes(
      GPS_UART, data, sizeof(data), 0
    );

    for (int i = 0; i < count; i++) {
      gps.encode((char)data[i]);
    }
  } while (count > 0);
}

// ---------- ULTRASONIC / ALERT ----------
void updateObstacle()
{
  unsigned long now = millis();
  if (now - lastDistanceCheck < 100) return;
  lastDistanceCheck = now;

  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  // Timeout prevents a missing echo from blocking for a second.
  unsigned long duration = pulseIn(ECHO_PIN, HIGH, 25000UL);

  distanceCm = duration == 0
    ? -1
    : (int)(duration * 0.0343f / 2.0f);

  bool obstacle =
    distanceCm >= 0 && distanceCm < OBSTACLE_DISTANCE;

  digitalWrite(ALERT_PIN, obstacle ? HIGH : LOW);

  if (obstacle != alertOn) {
    alertOn = obstacle;
    Serial.println(alertOn ? "[ALERT] ON" : "[ALERT] OFF");
  }
}

void printStatus()
{
  if (millis() - lastStatus < 2000) return;
  lastStatus = millis();

  Serial.print("[STATUS] Distance: ");
  if (distanceCm < 0) {
    Serial.print("no echo");
  } else {
    Serial.print(distanceCm);
    Serial.print(" cm");
  }

  Serial.print(" | GPS: ");
  if (freshGpsFix()) {
    Serial.print(gps.location.lat(), 6);
    Serial.print(", ");
    Serial.print(gps.location.lng(), 6);
  } else {
    Serial.print("waiting for fix");
  }

  Serial.print(" | Satellites used: ");
  if (gps.satellites.isValid()) {
    Serial.println(gps.satellites.value());
  } else {
    Serial.println("unknown");
  }
}

// ---------- SETUP ----------
void setup()
{
  digitalWrite(ALERT_PIN, LOW);
  pinMode(ALERT_PIN, OUTPUT);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  digitalWrite(TRIG_PIN, LOW);

  Serial.begin(115200);
  gsm.begin(9600, SERIAL_8N1, GSM_RX, GSM_TX);

  // GPS receives only: no GPIO4 or extra TX pin required.
  uart_config_t config = {};
  config.baud_rate = 9600;
  config.data_bits = UART_DATA_8_BITS;
  config.parity = UART_PARITY_DISABLE;
  config.stop_bits = UART_STOP_BITS_1;
  config.flow_ctrl = UART_HW_FLOWCTRL_DISABLE;

  ESP_ERROR_CHECK(uart_param_config(GPS_UART, &config));
  ESP_ERROR_CHECK(uart_set_pin(
    GPS_UART,
    UART_PIN_NO_CHANGE,
    GPS_RX,
    UART_PIN_NO_CHANGE,
    UART_PIN_NO_CHANGE
  ));
  ESP_ERROR_CHECK(uart_driver_install(
    GPS_UART, 2048, 0, 0, nullptr, 0
  ));

  Serial.println("\nCane started.");
  Serial.println("Obstacle threshold: below 30 cm.");
  Serial.println("First SMS attempt after 20 seconds.");
  Serial.println("Further SMS attempts every 2 minutes.");
}

// ---------- MAIN LOOP ----------
void loop()
{
  readGps();
  readGsm();
  updateObstacle();

  // Read again after ultrasonic measurement.
  readGps();
  readGsm();

  updateSms();
  printStatus();
}
