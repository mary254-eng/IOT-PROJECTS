// Gesture-to-speech glove prototype for a classic ESP32 DevKit (WROOM-32).
// Phone speech: connect to GloveSpeech, open http://192.168.4.1, tap Enable speech.
// Libraries: Adafruit GFX and Adafruit SSD1306. ESP32 board package required.
// Finger order throughout: thumb, index, middle, ring, little.

#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <math.h>

const char *AP_SSID = "GloveSpeech";
const char *AP_PASS = "glove1234"; // Change this for a public demonstration.
const uint8_t flexPin[5] = {32, 33, 34, 35, 36}; // ADC1, works with Wi-Fi.
const char *fingerName[5] = {"Thumb", "Index", "Middle", "Ring", "Little"};
const uint8_t MPU = 0x68;
const uint8_t OLED_ADDR = 0x3C;

WebServer server(80);
Adafruit_SSD1306 oled(128, 64, &Wire, -1);
bool oledOK = false;
bool imuOK = false;
int openADC[5], closedADC[5];
int16_t restAx = 0, restAy = 0, restAz = 0;
uint32_t eventId = 0;
String lastPhrase = "";
String candidate = "";
String activeGesture = "";
unsigned long candidateSince = 0;
unsigned long lastSample = 0;

const char PAGE[] PROGMEM = R"HTML(
<!doctype html><html><head><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Glove speech</title><style>
body{font:18px system-ui;background:#102544;color:white;margin:0;padding:28px;text-align:center}
main{max-width:540px;margin:auto}button{font:inherit;padding:14px 25px;border:0;border-radius:12px;background:#ef9dc0;color:#102544;font-weight:bold}
#phrase{font-size:32px;min-height:90px;margin:38px 0}small{color:#c8d4e6}
</style></head><body><main><h1>Gesture-to-Speech Glove</h1>
<p id="phrase">Waiting for a gesture...</p><button id="start">Enable speech</button>
<p id="status"><small>Connect to the glove Wi-Fi and keep this page open.</small></p></main>
<script>
let last=0,initialized=false,enabled=false,busy=false;
const phrase=document.getElementById('phrase');
const status=document.getElementById('status');
function say(t){if(!('speechSynthesis' in window)){status.textContent='Speech is unavailable in this browser';return;}
  speechSynthesis.cancel();let u=new SpeechSynthesisUtterance(t);u.lang='en-US';u.rate=.9;speechSynthesis.speak(u);}
document.getElementById('start').onclick=()=>{
  enabled=true;say('Speech ready');status.textContent='Speech enabled. Keep this page open.';
};
async function poll(){if(busy)return;busy=true;
 try{let r=await fetch('/event',{cache:'no-store'});let x=await r.json();
   if(!initialized){last=x.id;initialized=true;}
   else if(x.id!==last){last=x.id;phrase.textContent=x.phrase;if(enabled)say(x.phrase);}
 }catch(e){status.textContent='Connection lost. Reconnect to GloveSpeech.';}finally{busy=false;}}
setInterval(poll,350);poll();
</script></body></html>
)HTML";

void screen(const String &a, const String &b = "", const String &c = "") {
  Serial.println(a + " " + b + " " + c);
  if (!oledOK) return;
  oled.clearDisplay(); oled.setTextColor(SSD1306_WHITE); oled.setTextSize(1);
  oled.setCursor(0, 0); oled.println(a);
  oled.setCursor(0, 19); oled.println(b);
  oled.setCursor(0, 38); oled.println(c);
  oled.display();
}

bool readAccel(int16_t &x, int16_t &y, int16_t &z) {
  Wire.beginTransmission(MPU); Wire.write(0x3B);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(MPU, (uint8_t)6) != 6) return false;
  x = (int16_t)((Wire.read() << 8) | Wire.read());
  y = (int16_t)((Wire.read() << 8) | Wire.read());
  z = (int16_t)((Wire.read() << 8) | Wire.read());
  return true;
}

void takeCalibration(int dest[5]) {
  long sums[5] = {0,0,0,0,0};
  for (int n = 0; n < 80; n++) {
    for (int f = 0; f < 5; f++) sums[f] += analogRead(flexPin[f]);
    delay(15);
  }
  for (int f = 0; f < 5; f++) dest[f] = sums[f] / 80;
}

void calibrate() {
  screen("CALIBRATION", "Hold hand FLAT", "Keep wrist still");
  delay(3000); takeCalibration(openADC);
  if (imuOK) readAccel(restAx, restAy, restAz);
  screen("CALIBRATION", "Make a FIST", "Bend all fingers");
  delay(3000); takeCalibration(closedADC);
  for (int f = 0; f < 5; f++) {
    Serial.printf("%s: open=%d fist=%d span=%d\n",fingerName[f],openADC[f],closedADC[f],abs(openADC[f]-closedADC[f]));
    if (abs(openADC[f]-closedADC[f]) < 100) {
      screen("Sensor check", String(fingerName[f]), "Small ADC change");
      delay(1500);
    }
  }
}

// Returns fraction bent (0=open, 1=fully bent); calibration handles either ADC polarity.
float bend(int f) {
  int span = closedADC[f] - openADC[f];
  if (abs(span) < 100) return 0.0f; // Check this finger's wiring/calibration.
  float v = float(analogRead(flexPin[f]) - openADC[f]) / float(span);
  return fmaxf(0.0f, fminf(1.0f, v));
}

String classify() {
  bool b[5]; int count = 0;
  for (int i=0;i<5;i++) { b[i]=(bend(i)>0.55f); if(b[i])count++; }
  // Flat hand + wrist rotated significantly from its calibration position.
  if (count == 0) {
    if (imuOK) {
      int16_t ax,ay,az;
      if (readAccel(ax,ay,az)) {
        float dot=float(ax)*restAx+float(ay)*restAy+float(az)*restAz;
        float mag=sqrtf(float(ax)*ax+float(ay)*ay+float(az)*az) *
                  sqrtf(float(restAx)*restAx+float(restAy)*restAy+float(restAz)*restAz);
        if (mag>1000000.0f && dot/mag<0.82f) return "HELLO";
      }
    }
    return ""; // Flat, unrotated hand resets the gesture latch.
  }
  // Bent=1, straight=0. These are custom demonstration postures, not sign language.
  if ( b[0] &&  b[1] &&  b[2] &&  b[3] &&  b[4]) return "HELP ME";
  if ( b[0] && !b[1] &&  b[2] &&  b[3] &&  b[4]) return "YES";
  if ( b[0] && !b[1] && !b[2] &&  b[3] &&  b[4]) return "NO";
  if (!b[0] &&  b[1] &&  b[2] &&  b[3] &&  b[4]) return "I NEED WATER";
  if (!b[0] && !b[1] &&  b[2] &&  b[3] &&  b[4]) return "THANK YOU";
  return "?"; // Other postures are not announced.
}

void setup() {
  Serial.begin(115200);
  analogReadResolution(12);
  Wire.begin(21,22); // SDA, SCL
  oledOK=oled.begin(SSD1306_SWITCHCAPVCC,OLED_ADDR);
  Wire.beginTransmission(MPU); Wire.write(0x6B); Wire.write(0x00);
  imuOK=(Wire.endTransmission()==0);
  if (!imuOK) screen("MPU6050 missing", "Static phrases work", "HELLO unavailable");
  calibrate();
  WiFi.mode(WIFI_AP);
  if (!WiFi.softAP(AP_SSID,AP_PASS)) screen("Wi-Fi AP failed");
  server.on("/",[](){server.send_P(200,"text/html",PAGE);});
  server.on("/event",[](){
    server.sendHeader("Cache-Control","no-store");
    server.send(200,"application/json",String("{\"id\":")+eventId+",\"phrase\":\""+lastPhrase+"\"}");
  });
  server.begin();
  screen("GloveSpeech", "192.168.4.1", "Tap Enable speech");
}

void loop() {
  server.handleClient();
  if (millis()-lastSample < 35) return;
  lastSample=millis();
  String g=classify();
  if (g!=candidate) {candidate=g;candidateSince=millis();return;}
  if (millis()-candidateSince<650 || g==activeGesture) return;
  // A different recognized gesture can follow directly. Return to flat hand to repeat the same one.
  activeGesture=g;
  if (g=="" || g=="?") return;
  lastPhrase=g; eventId++;
  screen("Gesture detected",g,"Phone will speak");
}
