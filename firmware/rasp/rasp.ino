/*
  =====================================================================
  XLR8 WI-FI DIFFERENTIAL DRIVE BOT - Arduino IDE (Raspberry Pi Pico W)

  ESP-01 controller:
    SSID     = babydoll
    PASSWORD = 12345679
    UDP PORT = 80

  ESP-01 sends:
    "x, y, z\n"

  Pico W replies:
    "A"

  Motor driver:
    L298N

  =====================================================================
*/

#include <WiFi.h>
#include <WiFiUdp.h>
#include <math.h>
#include <string.h>
#include <stdlib.h>


// --------------------------------------------------------- SETTINGS

const char* AP_SSID  = "babydoll";
const char* PASSWORD = "12345679";

const uint16_t PORT = 80;

const int AP_CHANNEL = 6;

#define SEND_ACK 1

#define BENCH_TEST 0


// --------------------------------------------------------- MOTOR PIN CONFIGURATION
//
// Your current wiring:
//
// GP8  -> ENA
// GP9  -> ENB
// GP10 -> IN1
// GP11 -> IN2
// GP12 -> IN3
// GP14 -> IN4
//
// IMPORTANT:
// Remove ENA and ENB jumpers from the L298N if present.
//

const uint8_t LEFT_IN1 = 10;
const uint8_t LEFT_IN2 = 11;
const uint8_t LEFT_EN  = 8;

const uint8_t RIGHT_IN1 = 12;
const uint8_t RIGHT_IN2 = 14;
const uint8_t RIGHT_EN  = 9;


const uint32_t PWM_FREQ  = 1000;
const uint32_t PWM_RANGE = 65535;


// --------------------------------------------------------- DRIVE TUNING

const float TILT_RANGE  = 10.0f;    // more sensitive
const float DEADZONE    = 0.08f;   // less dead area
const float MIN_DUTY    = 0.40f;   // stronger starting power
const float SPEED_LIMIT = 0.80f;   // maximum speed
const float STEER_GAIN  = 1.00f;   // more sensitive steering
const float RAMP_STEP   = 0.35f;   // faster acceleration


// Change these if direction is reversed
const bool SWAP_MOTORS  = false;
const bool INVERT_LEFT  = false;
const bool INVERT_RIGHT = false;


// Stop motors if controller stops sending data
const uint32_t LINK_TIMEOUT_MS = 500;


// --------------------------------------------------------- VARIABLES

float gx = 0.0f;
float gy = 0.0f;
float gz = 0.0f;

float leftOut  = 0.0f;
float rightOut = 0.0f;

uint32_t lastDataMs = 0;
uint32_t lastBlink  = 0;

bool ledOn = false;
bool motorsStopped = true;

WiFiUDP udp;


// --------------------------------------------------------- HELPERS

static inline float clampf(float value, float low, float high) {

  if (value < low)
    return low;

  if (value > high)
    return high;

  return value;
}


// --------------------------------------------------------- DEADZONE

static float deadzone(float value) {

  if (fabsf(value) < DEADZONE)
    return 0.0f;

  float sign = (value > 0.0f) ? 1.0f : -1.0f;

  return sign *
         (fabsf(value) - DEADZONE) /
         (1.0f - DEADZONE);
}


// --------------------------------------------------------- RAMP

static float ramp(float current, float target) {

  float delta = target - current;

  if (delta > RAMP_STEP)
    return current + RAMP_STEP;

  if (delta < -RAMP_STEP)
    return current - RAMP_STEP;

  return target;
}


// --------------------------------------------------------- MOTOR CONTROL

void driveOne(
  uint8_t in1,
  uint8_t in2,
  uint8_t en,
  float value,
  bool invert
) {

  if (invert)
    value = -value;


  // FORWARD
  if (value > 0.0f) {

    digitalWrite(in1, HIGH);
    digitalWrite(in2, LOW);
  }


  // BACKWARD
  else if (value < 0.0f) {

    digitalWrite(in1, LOW);
    digitalWrite(in2, HIGH);
  }


  // STOP
  else {

    digitalWrite(in1, LOW);
    digitalWrite(in2, LOW);

    analogWrite(en, 0);

    return;
  }


  // Convert -1...+1 to PWM
  float duty =
    MIN_DUTY +
    (1.0f - MIN_DUTY) * fabsf(value);


  duty = clampf(duty, 0.0f, 1.0f);


  analogWrite(
    en,
    (int)(duty * PWM_RANGE)
  );
}


// --------------------------------------------------------- APPLY OUTPUTS

void applyOutputs(float left, float right) {

  if (SWAP_MOTORS) {

    float swap = left;

    left = right;
    right = swap;
  }


  driveOne(
    LEFT_IN1,
    LEFT_IN2,
    LEFT_EN,
    left,
    INVERT_LEFT
  );


  driveOne(
    RIGHT_IN1,
    RIGHT_IN2,
    RIGHT_EN,
    right,
    INVERT_RIGHT
  );
}


// =========================================================
// DIFFERENTIAL DRIVE
// =========================================================
//
// pitch = forward/backward
// roll  = left/right
//
// left  = throttle + steering
// right = throttle - steering
//

void updateMotors(float pitch, float roll) {

  // -------------------------------------------------------
  // THROTTLE
  // -------------------------------------------------------

  float throttle =
    deadzone(
      clampf(
        pitch / TILT_RANGE,
        -1.0f,
        1.0f
      )
    );


  // -------------------------------------------------------
  // STEERING
  // -------------------------------------------------------

  float steering =
    deadzone(
      clampf(
        roll / TILT_RANGE,
        -1.0f,
        1.0f
      )
    ) * STEER_GAIN;


  // -------------------------------------------------------
  // DIFFERENTIAL MIXING
  // -------------------------------------------------------

  float left =
    clampf(
      throttle + steering,
      -1.0f,
      1.0f
    ) * SPEED_LIMIT;


  float right =
    clampf(
      throttle - steering,
      -1.0f,
      1.0f
    ) * SPEED_LIMIT;


  // -------------------------------------------------------
  // RAMP
  // -------------------------------------------------------

  leftOut =
    ramp(
      leftOut,
      left
    );


  rightOut =
    ramp(
      rightOut,
      right
    );


  // -------------------------------------------------------
  // APPLY
  // -------------------------------------------------------

  applyOutputs(
    leftOut,
    rightOut
  );
}


// =========================================================
// STOP MOTORS
// =========================================================

void stopMotors() {

  leftOut = 0.0f;
  rightOut = 0.0f;


  digitalWrite(
    LEFT_IN1,
    LOW
  );

  digitalWrite(
    LEFT_IN2,
    LOW
  );

  analogWrite(
    LEFT_EN,
    0
  );


  digitalWrite(
    RIGHT_IN1,
    LOW
  );

  digitalWrite(
    RIGHT_IN2,
    LOW
  );

  analogWrite(
    RIGHT_EN,
    0
  );
}


// --------------------------------------------------------- WIFI STATUS

bool stationsConnected() {

  return WiFi.softAPgetStationNum() > 0;
}


// --------------------------------------------------------- LED STATUS

void updateLed() {

  // Data recently received
  if (millis() - lastDataMs < 1000) {

    digitalWrite(
      LED_BUILTIN,
      HIGH
    );

    ledOn = true;

    return;
  }


  uint32_t blinkRate =
    stationsConnected()
    ? 600
    : 100;


  if (millis() - lastBlink >= blinkRate) {

    lastBlink = millis();

    ledOn = !ledOn;

    digitalWrite(
      LED_BUILTIN,
      ledOn ? HIGH : LOW
    );
  }
}


// --------------------------------------------------------- PARSING
//
// Accepts:
//
// 0.12, -1.34, 9.80
//
// Also accepts:
//
// 0.12 -1.34 9.80
//

bool parseLine(char* raw) {

  // Convert comma/tab to spaces
  for (
    char* p = raw;
    *p;
    p++
  ) {

    if (*p == ',' || *p == '\t')
      *p = ' ';
  }


  float values[3];

  int count = 0;

  char* save = nullptr;


  for (
    char* piece =
      strtok_r(
        raw,
        " ",
        &save
      );

    piece;

    piece =
      strtok_r(
        nullptr,
        " ",
        &save
      )
  ) {

    // More than 3 values
    if (count >= 3)
      return false;


    char* end = nullptr;

    float value =
      strtof(
        piece,
        &end
      );


    // Not a valid number
    if (
      end == piece ||
      *end != '\0'
    ) {

      return false;
    }


    values[count++] = value;
  }


  // Must have exactly 3 values
  if (count != 3)
    return false;


  gx = values[0];
  gy = values[1];
  gz = values[2];


  return true;
}


// --------------------------------------------------------- USE DATA

void handleReading() {

  lastDataMs = millis();

  motorsStopped = false;


  // gx = roll
  // gy = pitch

  updateMotors(
    gy,
    gx
  );


  Serial.print(F("gx="));
  Serial.print(gx, 2);

  Serial.print(F(" gy="));
  Serial.print(gy, 2);

  Serial.print(F(" gz="));
  Serial.print(gz, 2);

  Serial.print(F(" | L="));
  Serial.print(leftOut, 2);

  Serial.print(F(" R="));
  Serial.println(rightOut, 2);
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


  // Read all waiting packets
  while (
    (size = udp.parsePacket()) > 0
  ) {

    char buffer[128];


    int received =
      udp.read(
        buffer,
        sizeof(buffer) - 1
      );


    if (received < 0)
      received = 0;


    buffer[received] = '\0';


    // Remember sender
    sender =
      udp.remoteIP();


    senderPort =
      udp.remotePort();


    haveSender = true;


    // Remove carriage return
    for (
      char* p = buffer;
      *p;
      p++
    ) {

      if (*p == '\r')
        *p = '\n';
    }


    // Find newest line
    char* save = nullptr;


    for (
      char* line =
        strtok_r(
          buffer,
          "\n",
          &save
        );

      line;

      line =
        strtok_r(
          nullptr,
          "\n",
          &save
        )
    ) {

      if (*line == '\0')
        continue;


      strncpy(
        newest,
        line,
        sizeof(newest) - 1
      );


      newest[
        sizeof(newest) - 1
      ] = '\0';


      haveNewest = true;
    }
  }


  // -------------------------------------------------------
  // SEND ACK
  // -------------------------------------------------------

#if SEND_ACK

  if (haveSender) {

    udp.beginPacket(
      sender,
      senderPort
    );


    udp.write(
      (const uint8_t*)"A",
      1
    );


    udp.endPacket();
  }

#else

  (void)haveSender;
  (void)senderPort;

#endif


  // -------------------------------------------------------
  // PROCESS NEWEST DATA
  // -------------------------------------------------------

  if (
    haveNewest &&
    parseLine(newest)
  ) {

    handleReading();
  }
}


// =========================================================
// MOTOR BENCH TEST
// =========================================================

void testMotors() {

  const char* names[] = {

    "forward",
    "backward",
    "spin right",
    "spin left"
  };


  const float lefts[] = {

     0.6f,
    -0.6f,
     0.6f,
    -0.6f
  };


  const float rights[] = {

     0.6f,
    -0.6f,
    -0.6f,
     0.6f
  };


  for (
    int index = 0;
    index < 4;
    index++
  ) {

    Serial.print(F("testing: "));

    Serial.println(
      names[index]
    );


    applyOutputs(
      lefts[index],
      rights[index]
    );


    delay(1000);


    stopMotors();


    delay(500);
  }


  Serial.println(
    F("test done")
  );
}


// =========================================================
// SETUP
// =========================================================

void setup() {

  Serial.begin(115200);

  delay(200);


  // -------------------------------------------------------
  // MOTOR PINS
  // -------------------------------------------------------

  pinMode(
    LEFT_IN1,
    OUTPUT
  );

  pinMode(
    LEFT_IN2,
    OUTPUT
  );

  pinMode(
    LEFT_EN,
    OUTPUT
  );


  pinMode(
    RIGHT_IN1,
    OUTPUT
  );

  pinMode(
    RIGHT_IN2,
    OUTPUT
  );

  pinMode(
    RIGHT_EN,
    OUTPUT
  );


  // -------------------------------------------------------
  // PWM
  // -------------------------------------------------------

  analogWriteFreq(
    PWM_FREQ
  );

  analogWriteRange(
    PWM_RANGE
  );


  // Stop motors immediately
  stopMotors();


  // -------------------------------------------------------
  // WIFI ACCESS POINT
  // -------------------------------------------------------

  Serial.println();

  Serial.println(
    F("XLR8 bot - WiFi differential drive")
  );


  if (
    !WiFi.softAP(
      AP_SSID,
      PASSWORD,
      AP_CHANNEL
    )
  ) {

    Serial.println(
      F("softAP failed!")
    );
  }


  // Wait for WiFi
  while (
    WiFi.softAPIP() ==
    IPAddress(0, 0, 0, 0)
  ) {

    delay(100);
  }


  // -------------------------------------------------------
  // LED
  // -------------------------------------------------------

  pinMode(
    LED_BUILTIN,
    OUTPUT
  );

  digitalWrite(
    LED_BUILTIN,
    LOW
  );


  // -------------------------------------------------------
  // SERIAL INFORMATION
  // -------------------------------------------------------

  Serial.print(
    F("Network name : ")
  );

  Serial.println(
    AP_SSID
  );


  Serial.print(
    F("IP address   : ")
  );

  Serial.println(
    WiFi.softAPIP()
  );


  Serial.print(
    F("Channel      : ")
  );

  Serial.println(
    AP_CHANNEL
  );


  // -------------------------------------------------------
  // UDP
  // -------------------------------------------------------

  udp.begin(
    PORT
  );


  Serial.print(
    F("Listening for UDP on port ")
  );

  Serial.println(
    PORT
  );


  Serial.println();


  lastDataMs = millis();

  lastBlink = millis();


#if BENCH_TEST

  testMotors();

#endif
}


// =========================================================
// LOOP
// =========================================================

void loop() {

  // Receive controller data
  drainPackets();


  // -------------------------------------------------------
  // FAIL SAFE
  // -------------------------------------------------------

  if (
    !motorsStopped &&
    (millis() - lastDataMs >
     LINK_TIMEOUT_MS)
  ) {

    stopMotors();

    motorsStopped = true;


    Serial.println(
      F("-- link lost, motors stopped --")
    );
  }


  // LED status
  updateLed();
}