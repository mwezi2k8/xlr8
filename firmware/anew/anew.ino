/*
=====================================================================
 XLR8 BOT — WiFi TILT REMOTE + 3x IR LINE FOLLOWER
 (Ultrasonic radar + servo REMOVED per rule change — controller no
 longer runs autonomous obstacle avoidance. Auto mode is now a
 dumb-but-reliable line follower for the Black Box obstacle only.)

 ESP-01 controller sends:  "x, y, z\n"   over UDP
 Pico W replies:           "A"

 Motor driver: L298N

 MODE SWITCH (GP21, pulled up):
   HIGH = REMOTE (tilt control, WiFi)
   LOW  = LINE FOLLOW (3x IR sensors)
   Flip it only when you're lined up at the Black Box's black line,
   flip back to REMOTE right after you clear it.

 IR SENSORS (reusing the pins freed by removing ultrasonic + servo):
   LEFT   -> GP17
   CENTER -> GP18
   RIGHT  -> GP19

 CHANGE LOG vs previous version:
   - Removed: Servo.h, TRIG/ECHO pins, radar scan, avoidObstacle(),
     reverseCar(), obstacleDetected(), readDistance() — all gone.
   - Added: digital 3-IR line follower on the freed pins.
   - Added: input smoothing (EMA filter) on incoming tilt data.
   - Added: expo curve on throttle/steering — fine control near
     center, full power still available at max tilt.
   - Added: asymmetric, time-based ramping — smooth acceleration,
     fast stop/reversal (so you can catch the bot before it slides
     off a narrow obstacle).
   - Retuned MIN_DUTY / SPEED_LIMIT / STEER_GAIN / TILT_RANGE for
     200 RPM motors + rubber-banded wheels (see comments below).
   - Removed dead BENCH_TEST hook (called an undefined testMotors()
     if ever enabled — would not have compiled).
=====================================================================
*/

#include <WiFi.h>
#include <WiFiUdp.h>
#include <math.h>
#include <string.h>
#include <stdlib.h>

// =========================================================
// WIFI / UDP
// =========================================================

const char* AP_SSID  = "babydoll";
const char* PASSWORD = "12345679";
const uint16_t PORT  = 80;
const int AP_CHANNEL = 6;

#define SEND_ACK 1

// =========================================================
// MOTOR PINS
// =========================================================

const uint8_t LEFT_IN1 = 10;
const uint8_t LEFT_IN2 = 11;
const uint8_t LEFT_EN  = 8;

const uint8_t RIGHT_IN1 = 12;
const uint8_t RIGHT_IN2 = 14;
const uint8_t RIGHT_EN  = 9;

const uint8_t MODE_SWITCH_PIN = 21;   // was SW2 — same physical pin

// =========================================================
// PWM
// =========================================================

const uint32_t PWM_FREQ  = 1000;
const uint32_t PWM_RANGE = 65535;

// =========================================================
// DRIVE TUNING — retuned for 200 RPM motors, ~70mm wheels,
// rubber-band grip. These are starting points from physics,
// not guarantees — verify on the actual arena surface.
// =========================================================

// Wider than before (was 7°). Sensitivity that high means normal
// hand tremor swings you through the full output range — that was
// almost certainly your "not smooth" problem. 10° means you need a
// clearer, more deliberate tilt to hit full power, which is what
// you want on a technical course.
const float TILT_RANGE  = 10.0f;

// Slightly larger deadzone to reject noise/tremor sitting at center.
const float DEADZONE    = 0.10f;

// Raised from 0.30. Rubber bands add rolling resistance, and you
// need enough torque floor to not stall on the Slip Summit incline.
// TEST THIS FIRST on the ramp: if it stalls partway up, raise to
// 0.45; if it lurches/jumps on flat ground, drop to 0.35.
const float MIN_DUTY    = 0.40f;

// Capped from 1.00. This course punishes falling off a lot more
// (checkpoint reset, wasted time) than it rewards top speed. Precision
// > raw speed on Slacky Bridge, Crissy Crossy, S canyon, Zip Zap Zoo.
const float SPEED_LIMIT = 0.80f;

// Raised from 0.85. Rubber bands increase pivot friction during
// skid-steer turns — steering needs more authority to actually turn.
const float STEER_GAIN  = 1.00f;

// Expo curve: near-center inputs get compressed (fine control),
// max tilt still reaches full output (no torque lost for climbing).
// Steering gets more expo than throttle — the narrow zigzag
// obstacles need much finer heading control than speed control.
const float EXPO_THROTTLE = 0.55f;
const float EXPO_STEER    = 0.65f;

// Smooths noisy incoming tilt values before they ever reach the
// mixer. Lower = smoother but laggier, higher = snappier but noisier.
const float FILTER_ALPHA = 0.50f;

// Asymmetric, time-based ramp (units: fraction of full output per
// second). Smooth acceleration avoids wheelspin/tipping; fast
// deceleration/reversal lets you actually catch a slide before it
// puts you off the track.
const float RAMP_UP_RATE   = 3.0f;   // ~0.33s to go 0 -> full
const float RAMP_DOWN_RATE = 9.0f;   // ~0.11s to stop/reverse

// Change these only if a motor spins the wrong way / sides are swapped.
const bool SWAP_MOTORS  = false;
const bool INVERT_LEFT  = false;
const bool INVERT_RIGHT = false;

// Stop motors if controller stops sending data
const uint32_t LINK_TIMEOUT_MS = 500;

// =========================================================
// IR LINE FOLLOWER (Black Box obstacle only)
// =========================================================

const uint8_t IR_LEFT   = 17;
const uint8_t IR_CENTER = 18;
const uint8_t IR_RIGHT  = 19;

// Most cheap LM393 IR modules output LOW when they see a dark line,
// HIGH over a light surface. If yours are the opposite, flip this
// to 0 — nothing else needs to change.
#define LINE_DETECTED_LOW 1

// Speeds are in the same 0..1 scale as remote drive (MIN_DUTY floor
// still applies underneath — see driveOne()). Start here, tune on
// a taped-down line before your run if you get the chance.
const float LINE_FORWARD_SPEED = 0.45f;
const float LINE_TURN_SPEED    = 0.60f;
const uint32_t LINE_LOST_MS    = 400;   // how long to coast on last known direction before stopping

// =========================================================
// STATE
// =========================================================

float gx = 0.0f, gy = 0.0f, gz = 0.0f;         // raw incoming
float gxFilt = 0.0f, gyFilt = 0.0f;            // smoothed

float leftOut  = 0.0f;
float rightOut = 0.0f;

uint32_t lastDataMs = 0;
uint32_t lastBlink  = 0;
uint32_t lastMotorUpdateMs = 0;

int   lastLineDir      = 0;   // -1 left, 0 straight, +1 right
uint32_t lineLostSinceMs = 0;

bool ledOn = false;
bool motorsStopped = true;

WiFiUDP udp;

// =========================================================
// HELPERS
// =========================================================

static inline float clampf(float v, float lo, float hi) {
  if (v < lo) return lo;
  if (v > hi) return hi;
  return v;
}

static float deadzone(float value) {
  if (fabsf(value) < DEADZONE) return 0.0f;
  float sign = (value > 0.0f) ? 1.0f : -1.0f;
  return sign * (fabsf(value) - DEADZONE) / (1.0f - DEADZONE);
}

// Expo blend: keeps output = input at the extremes (±1), but
// compresses everything near 0 for finer control.
static float applyExpo(float x, float expo) {
  x = clampf(x, -1.0f, 1.0f);
  return expo * x * x * x + (1.0f - expo) * x;
}

// Asymmetric, time-based ramp: fast when slowing/reversing,
// smooth when speeding up in the same direction.
static float ramp(float current, float target, float dt) {
  bool sameDir = (current >= 0 && target >= 0) || (current <= 0 && target <= 0);
  bool speedingUp = fabsf(target) > fabsf(current);
  float rate = (sameDir && speedingUp) ? RAMP_UP_RATE : RAMP_DOWN_RATE;
  float maxStep = rate * dt;

  float delta = target - current;
  if (delta > maxStep)  return current + maxStep;
  if (delta < -maxStep) return current - maxStep;
  return target;
}

// =========================================================
// MOTOR CONTROL
// =========================================================

void driveOne(uint8_t in1, uint8_t in2, uint8_t en, float value, bool invert) {
  if (invert) value = -value;

  if (value > 0.0f) {
    digitalWrite(in1, HIGH);
    digitalWrite(in2, LOW);
  } else if (value < 0.0f) {
    digitalWrite(in1, LOW);
    digitalWrite(in2, HIGH);
  } else {
    digitalWrite(in1, LOW);
    digitalWrite(in2, LOW);
    analogWrite(en, 0);
    return;
  }

  float duty = MIN_DUTY + (1.0f - MIN_DUTY) * fabsf(value);
  duty = clampf(duty, 0.0f, 1.0f);
  analogWrite(en, (int)(duty * PWM_RANGE));
}

void applyOutputs(float left, float right) {
  if (SWAP_MOTORS) {
    float t = left; left = right; right = t;
  }
  driveOne(LEFT_IN1, LEFT_IN2, LEFT_EN, left, INVERT_LEFT);
  driveOne(RIGHT_IN1, RIGHT_IN2, RIGHT_EN, right, INVERT_RIGHT);
}

void stopMotors() {
  leftOut = 0.0f;
  rightOut = 0.0f;
  digitalWrite(LEFT_IN1, LOW);
  digitalWrite(LEFT_IN2, LOW);
  analogWrite(LEFT_EN, 0);
  digitalWrite(RIGHT_IN1, LOW);
  digitalWrite(RIGHT_IN2, LOW);
  analogWrite(RIGHT_EN, 0);
}

// =========================================================
// DIFFERENTIAL DRIVE (REMOTE MODE)
// =========================================================

void updateMotors(float pitch, float roll) {
  uint32_t now = millis();
  float dt = (now - lastMotorUpdateMs) / 1000.0f;
  lastMotorUpdateMs = now;
  dt = clampf(dt, 0.001f, 0.10f);   // clamp so a stall/pause doesn't cause a huge jump

  float throttle = applyExpo(deadzone(clampf(pitch / TILT_RANGE, -1.0f, 1.0f)), EXPO_THROTTLE);
  float steering = applyExpo(deadzone(clampf(roll  / TILT_RANGE, -1.0f, 1.0f)), EXPO_STEER) * STEER_GAIN;

  float left  = clampf(throttle + steering, -1.0f, 1.0f) * SPEED_LIMIT;
  float right = clampf(throttle - steering, -1.0f, 1.0f) * SPEED_LIMIT;

  leftOut  = ramp(leftOut,  left,  dt);
  rightOut = ramp(rightOut, right, dt);

  applyOutputs(leftOut, rightOut);
}

// =========================================================
// IR LINE FOLLOWER (AUTO MODE — Black Box only)
// =========================================================

static inline bool onLine(uint8_t pin) {
#if LINE_DETECTED_LOW
  return digitalRead(pin) == LOW;
#else
  return digitalRead(pin) == HIGH;
#endif
}

// NOTE ON SIGN CONVENTION: this bot drives forward with NEGATIVE
// applyOutputs() values (confirmed by the old autonomous-forward
// call in the previous version of this code). lineDrive() wraps
// that so you just think in "forward speed" terms below.
void lineDrive(float leftFwd, float rightFwd) {
  applyOutputs(-leftFwd, -rightFwd);
}

void lineFollow() {
  bool L = onLine(IR_LEFT);
  bool C = onLine(IR_CENTER);
  bool R = onLine(IR_RIGHT);

  if (C && !L && !R) {
    lineDrive(LINE_FORWARD_SPEED, LINE_FORWARD_SPEED);
    lastLineDir = 0;
    lineLostSinceMs = 0;
  }
  else if (L && !R) {
    lineDrive(LINE_FORWARD_SPEED * 0.15f, LINE_TURN_SPEED);
    lastLineDir = -1;
    lineLostSinceMs = 0;
  }
  else if (R && !L) {
    lineDrive(LINE_TURN_SPEED, LINE_FORWARD_SPEED * 0.15f);
    lastLineDir = 1;
    lineLostSinceMs = 0;
  }
  else if (L && C && R) {
    // thick marker / intersection — go straight, slower
    lineDrive(LINE_FORWARD_SPEED * 0.7f, LINE_FORWARD_SPEED * 0.7f);
    lineLostSinceMs = 0;
  }
  else {
    // all sensors off the line
    if (lineLostSinceMs == 0) lineLostSinceMs = millis();

    if (millis() - lineLostSinceMs < LINE_LOST_MS) {
      if (lastLineDir < 0)      lineDrive(0.0f, LINE_TURN_SPEED * 0.8f);
      else if (lastLineDir > 0) lineDrive(LINE_TURN_SPEED * 0.8f, 0.0f);
      else                      lineDrive(LINE_FORWARD_SPEED * 0.6f, LINE_FORWARD_SPEED * 0.6f);
    } else {
      stopMotors();
    }
  }

  Serial.print("LINE L=");
  Serial.print(L);
  Serial.print(" C=");
  Serial.print(C);
  Serial.print(" R=");
  Serial.println(R);
}

// =========================================================
// WIFI / LED STATUS
// =========================================================

bool stationsConnected() {
  return WiFi.softAPgetStationNum() > 0;
}

void updateLed() {
  if (millis() - lastDataMs < 1000) {
    digitalWrite(LED_BUILTIN, HIGH);
    ledOn = true;
    return;
  }
  uint32_t blinkRate = stationsConnected() ? 600 : 100;
  if (millis() - lastBlink >= blinkRate) {
    lastBlink = millis();
    ledOn = !ledOn;
    digitalWrite(LED_BUILTIN, ledOn ? HIGH : LOW);
  }
}

// =========================================================
// PARSING
// =========================================================

bool parseLine(char* raw) {
  for (char* p = raw; *p; p++) {
    if (*p == ',' || *p == '\t') *p = ' ';
  }

  float values[3];
  int count = 0;
  char* save = nullptr;

  for (char* piece = strtok_r(raw, " ", &save); piece; piece = strtok_r(nullptr, " ", &save)) {
    if (count >= 3) return false;
    char* end = nullptr;
    float value = strtof(piece, &end);
    if (end == piece || *end != '\0') return false;
    values[count++] = value;
  }

  if (count != 3) return false;

  gx = values[0];
  gy = values[1];
  gz = values[2];
  return true;
}

// =========================================================
// USE DATA (REMOTE MODE)
// =========================================================

void handleReading() {
  lastDataMs = millis();
  motorsStopped = false;

  // Smooth the raw tilt before it hits the mixer
  gxFilt = FILTER_ALPHA * gx + (1.0f - FILTER_ALPHA) * gxFilt;
  gyFilt = FILTER_ALPHA * gy + (1.0f - FILTER_ALPHA) * gyFilt;

  // gx = roll (steering), gy = pitch (throttle)
  updateMotors(gyFilt, gxFilt);

  Serial.print("gx="); Serial.print(gx, 2);
  Serial.print(" gy="); Serial.print(gy, 2);
  Serial.print(" gz="); Serial.print(gz, 2);
  Serial.print(" | L="); Serial.print(leftOut, 2);
  Serial.print(" R="); Serial.println(rightOut, 2);
}

// =========================================================
// RECEIVE UDP PACKETS
// =========================================================

void drainPackets() {
  char newest[48];
  bool haveNewest = false;

  IPAddress sender;
  uint16_t senderPort = 0;
  bool haveSender = false;

  int size;
  while ((size = udp.parsePacket()) > 0) {
    char buffer[128];
    int received = udp.read(buffer, sizeof(buffer) - 1);
    if (received < 0) received = 0;
    buffer[received] = '\0';

    sender = udp.remoteIP();
    senderPort = udp.remotePort();
    haveSender = true;

    for (char* p = buffer; *p; p++) {
      if (*p == '\r') *p = '\n';
    }

    char* save = nullptr;
    for (char* line = strtok_r(buffer, "\n", &save); line; line = strtok_r(nullptr, "\n", &save)) {
      if (*line == '\0') continue;
      strncpy(newest, line, sizeof(newest) - 1);
      newest[sizeof(newest) - 1] = '\0';
      haveNewest = true;
    }
  }

#if SEND_ACK
  if (haveSender) {
    udp.beginPacket(sender, senderPort);
    udp.write((const uint8_t*)"A", 1);
    udp.endPacket();
  }
#else
  (void)haveSender;
  (void)senderPort;
#endif

  if (haveNewest && parseLine(newest)) {
    handleReading();
  }
}

// =========================================================
// SETUP
// =========================================================

void setup() {
  Serial.begin(115200);
  delay(200);

  pinMode(MODE_SWITCH_PIN, INPUT_PULLUP);

  pinMode(LEFT_IN1, OUTPUT);
  pinMode(LEFT_IN2, OUTPUT);
  pinMode(LEFT_EN, OUTPUT);
  pinMode(RIGHT_IN1, OUTPUT);
  pinMode(RIGHT_IN2, OUTPUT);
  pinMode(RIGHT_EN, OUTPUT);

  analogWriteFreq(PWM_FREQ);
  analogWriteRange(PWM_RANGE);

  stopMotors();

  pinMode(IR_LEFT, INPUT);
  pinMode(IR_CENTER, INPUT);
  pinMode(IR_RIGHT, INPUT);

  Serial.println();
  Serial.println(F("XLR8 bot - WiFi tilt remote + IR line follower"));

  // Explicit AP mode set — some WiFi core versions need this called
  // before softAP() even though softAP() is supposed to set it itself.
  WiFi.mode(WIFI_AP);
  delay(100);

  uint8_t apAttempts = 0;
  bool apOk = false;
  while (!apOk && apAttempts < 10) {
    apAttempts++;
    Serial.print(F("softAP attempt "));
    Serial.println(apAttempts);
    apOk = WiFi.softAP(AP_SSID, PASSWORD, AP_CHANNEL);
    if (!apOk) delay(300);
  }

  if (!apOk) {
    Serial.println(F("softAP FAILED after 10 attempts — check WiFi module wiring/power, or try a different AP_CHANNEL"));
  }

  uint32_t apWaitStart = millis();
  while (WiFi.softAPIP() == IPAddress(0, 0, 0, 0)) {
    delay(100);
    if (millis() - apWaitStart > 8000) {
      Serial.println(F("Still no AP IP after 8s — WiFi module may not be powered/responding. Check 3.3V rail and antenna connection."));
      apWaitStart = millis();
    }
  }

  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, LOW);

  Serial.print(F("Network name : ")); Serial.println(AP_SSID);
  Serial.print(F("IP address   : ")); Serial.println(WiFi.softAPIP());
  Serial.print(F("Channel      : ")); Serial.println(AP_CHANNEL);

  udp.begin(PORT);
  Serial.print(F("Listening for UDP on port ")); Serial.println(PORT);
  Serial.println();

  lastDataMs = millis();
  lastBlink = millis();
  lastMotorUpdateMs = millis();
}

// =========================================================
// LOOP
// =========================================================

void loop() {
  bool lineFollowMode = (digitalRead(MODE_SWITCH_PIN) == LOW);

  if (!lineFollowMode) {
    // ---------------- REMOTE MODE ----------------
    drainPackets();

    if (!motorsStopped && millis() - lastDataMs > LINK_TIMEOUT_MS) {
      stopMotors();
      motorsStopped = true;
      Serial.println("REMOTE TIMEOUT");
    }
  } else {
    // ---------------- LINE FOLLOW MODE (Black Box) ----------------
    motorsStopped = false;
    lineFollow();
  }

  updateLed();
  delay(15);   // faster loop = finer-grained ramp + quicker IR reaction
}
