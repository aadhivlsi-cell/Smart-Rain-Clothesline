/*
  IoT-Based Smart Rain Detection and Automatic Clothes Protection System
  Controller: ESP32 DevKit V1
  Mechanism: 12 V geared DC motor + BTS7960 H-bridge + two end-stop switches
  IoT: Blynk IoT (Virtual Pins V0..V3)

  SAFETY:
  - Test with the clothesline unloaded first.
  - Use a suitable fuse and a motor supply sized for motor stall current.
  - Keep motor power separate from ESP32 5 V/3.3 V logic; join grounds.
  - Fit mechanical stops and guard pinch points.
  - Do not rely on Wi-Fi for local rain protection; rain response works offline.
*/

#define BLYNK_TEMPLATE_ID   "YOUR_TEMPLATE_ID"
#define BLYNK_TEMPLATE_NAME "Smart Clothesline"
#define BLYNK_AUTH_TOKEN    "YOUR_AUTH_TOKEN"

#include <WiFi.h>
#include <BlynkSimpleEsp32.h>

char ssid[] = "YOUR_WIFI_NAME";
char pass[] = "YOUR_WIFI_PASSWORD";

// Pin assignments (ESP32 DevKit V1)
const int RAIN_PIN       = 34; // ADC1 input only; rain module AO, powered at 3.3 V
const int RPWM_PIN       = 25; // BTS7960 RPWM
const int LPWM_PIN       = 26; // BTS7960 LPWM
const int R_EN_PIN       = 27; // BTS7960 R_EN
const int L_EN_PIN       = 14; // BTS7960 L_EN
const int INNER_LIMIT_PIN = 32; // NC switch to GND; HIGH means actuated/open
const int OUTER_LIMIT_PIN = 33; // NC switch to GND; HIGH means actuated/open
const int MANUAL_IN_PIN   = 18; // momentary button to GND
const int MANUAL_OUT_PIN  = 19; // momentary button to GND

// Calibrate these after observing raw ADC values on your sensor.
// On many modules, wet gives a lower ADC value. Reverse comparison if needed.
const int WET_THRESHOLD = 1800;
const int DRY_THRESHOLD = 2300; // hysteresis: must be above this to declare dry
const unsigned long RAIN_CONFIRM_MS = 1200;
const unsigned long DRY_CONFIRM_MS  = 30000;
const unsigned long STATUS_PERIOD_MS = 5000;
const int MOTOR_PWM = 190; // 0..255; start low and increase only as needed

enum PositionState { UNKNOWN_POS, OUTSIDE, INSIDE, MOVING_IN, MOVING_OUT, STOPPED };
PositionState positionState = UNKNOWN_POS;

bool rainDetected = false;
bool autoMode = true;
bool motorRunning = false;
unsigned long wetSince = 0, drySince = 0, lastStatus = 0;
unsigned long moveStarted = 0;
const unsigned long MAX_MOVE_MS = 25000; // fail-safe timeout; tune to mechanism

BlynkTimer timer;

void motorStop() {
  ledcWrite(RPWM_PIN, 0);
  ledcWrite(LPWM_PIN, 0);
  motorRunning = false;
}
void motorIn() { // retract line under cover
  ledcWrite(LPWM_PIN, 0);
  ledcWrite(RPWM_PIN, MOTOR_PWM);
  motorRunning = true;
}
void motorOut() { // extend line to drying position
  ledcWrite(RPWM_PIN, 0);
  ledcWrite(LPWM_PIN, MOTOR_PWM);
  motorRunning = true;
}

bool innerReached() { return digitalRead(INNER_LIMIT_PIN) == HIGH; }
bool outerReached() { return digitalRead(OUTER_LIMIT_PIN) == HIGH; }

void publishStatus() {
  if (Blynk.connected()) {
    Blynk.virtualWrite(V0, rainDetected ? 1 : 0);
    Blynk.virtualWrite(V1, (int)positionState);
    Blynk.virtualWrite(V2, autoMode ? 1 : 0);
    Blynk.virtualWrite(V3, analogRead(RAIN_PIN));
  }
}

void startRetract() {
  if (innerReached()) {
    motorStop(); positionState = INSIDE; return;
  }
  positionState = MOVING_IN;
  moveStarted = millis();
  motorIn();
}
void startExtend() {
  if (outerReached()) {
    motorStop(); positionState = OUTSIDE; return;
  }
  positionState = MOVING_OUT;
  moveStarted = millis();
  motorOut();
}

void updateRain() {
  int raw = analogRead(RAIN_PIN);
  unsigned long now = millis();

  if (raw < WET_THRESHOLD) {
    if (wetSince == 0) wetSince = now;
    if (now - wetSince >= RAIN_CONFIRM_MS) {
      rainDetected = true;
      drySince = 0;
    }
  } else if (raw > DRY_THRESHOLD) {
    wetSince = 0;
    if (drySince == 0) drySince = now;
    if (now - drySince >= DRY_CONFIRM_MS) rainDetected = false;
  } else {
    wetSince = 0;
    drySince = 0; // ambiguous zone; retain previous rain state
  }

  // Local automatic protection remains active even when Wi-Fi is unavailable.
  if (autoMode && rainDetected && positionState != INSIDE && positionState != MOVING_IN) {
    startRetract();
  }

  if (positionState == MOVING_IN && innerReached()) {
    motorStop(); positionState = INSIDE;
  }
  if (positionState == MOVING_OUT && outerReached()) {
    motorStop(); positionState = OUTSIDE;
  }

  if (motorRunning && now - moveStarted > MAX_MOVE_MS) {
    motorStop(); positionState = STOPPED; // timeout / jam / failed limit switch
  }

  if (now - lastStatus >= STATUS_PERIOD_MS) {
    lastStatus = now;
    publishStatus();
    Serial.printf("rainRaw=%d rain=%d position=%d auto=%d\n",
                  raw, rainDetected, positionState, autoMode);
  }
}

BLYNK_WRITE(V2) {
  autoMode = param.asInt() == 1;
}
BLYNK_WRITE(V4) { // momentary app button: 1 retract, 0 release
  if (param.asInt() == 1) startRetract();
}
BLYNK_WRITE(V5) { // momentary app button: 1 extend, 0 release
  if (param.asInt() == 1 && !rainDetected) startExtend();
}

void setup() {
  Serial.begin(115200);
  pinMode(INNER_LIMIT_PIN, INPUT_PULLUP);
  pinMode(OUTER_LIMIT_PIN, INPUT_PULLUP);
  pinMode(MANUAL_IN_PIN, INPUT_PULLUP);
  pinMode(MANUAL_OUT_PIN, INPUT_PULLUP);

  // ESP32 Arduino core 3.x LEDC pin API.
  ledcAttach(RPWM_PIN, 1000, 8);
  ledcAttach(LPWM_PIN, 1000, 8);
  pinMode(R_EN_PIN, OUTPUT); pinMode(L_EN_PIN, OUTPUT);
  digitalWrite(R_EN_PIN, HIGH); digitalWrite(L_EN_PIN, HIGH);
  motorStop();

  // Establish position from end stops if possible.
  if (innerReached()) positionState = INSIDE;
  else if (outerReached()) positionState = OUTSIDE;

  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);
  timer.setInterval(500L, updateRain);
}

void loop() {
  Blynk.run();
  timer.run();

  // Physical manual controls. Automatic rain retraction has priority.
  if (digitalRead(MANUAL_IN_PIN) == LOW) startRetract();
  else if (digitalRead(MANUAL_OUT_PIN) == LOW && !rainDetected) startExtend();
}
