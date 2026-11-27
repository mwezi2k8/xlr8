/*
=====================================================================
 XLR8 WI-FI DIFFERENTIAL DRIVE BOT
 REMOTE CONTROL + HC-SR04 + SG90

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

 ULTRASONIC:
   TRIG -> GP17
   ECHO -> GP18

 SERVO:
   SIGNAL -> GP19

=====================================================================
*/

#include <WiFi.h>
#include <WiFiUdp.h>
#include <Servo.h>
#include <math.h>
#include <string.h>
#include <stdlib.h>

// ---------------------------------------------------------
// SETTINGS

const char* AP_SSID  = "babydoll";
const char* PASSWORD = "12345679";

const uint16_t PORT = 80;

const int AP_CHANNEL = 6;

#define SEND_ACK 1
#define BENCH_TEST 0


// ---------------------------------------------------------
// MOTOR PIN CONFIGURATION
int i = 0;
const uint8_t LEFT_IN1 = 10;
const uint8_t LEFT_IN2 = 11;
const uint8_t LEFT_EN  = 8;

const uint8_t RIGHT_IN1 = 12;
const uint8_t RIGHT_IN2 = 14;
const uint8_t RIGHT_EN  = 9;
const uint8_t SW2 = 21;


// ---------------------------------------------------------
// PWM

const uint32_t PWM_FREQ  = 1000;
const uint32_t PWM_RANGE = 65535;


// ---------------------------------------------------------
// DRIVE TUNING

const float TILT_RANGE  = 10.0f;
const float DEADZONE    = 0.08f;
const float MIN_DUTY    = 0.40f;
const float SPEED_LIMIT = 0.90f;
const float STEER_GAIN  = 0.90f;
const float RAMP_STEP   = 0.35f;


// Change these if direction is reversed

const bool SWAP_MOTORS  = false;
const bool INVERT_LEFT  = false;
const bool INVERT_RIGHT = false;


// Stop motors if controller stops sending data

const uint32_t LINK_TIMEOUT_MS = 500;


// =========================================================
// ULTRASONIC SETTINGS
// =========================================================

const uint8_t TRIG_PIN = 17;
const uint8_t ECHO_PIN = 18;

const float OBSTACLE_DISTANCE = 30.0f;


// =========================================================
// SERVO SETTINGS
// =========================================================

const uint8_t SERVO_PIN = 19;

Servo radarServo;

const int SERVO_LEFT   = 170;
const int SERVO_CENTER = 90;
const int SERVO_RIGHT  = 10;

// =========================================================
// ULTRASONIC MODE SETTINGS
// =========================================================
const float AUTO_SPEED = 0.65f;        // Normal ultrasonic speed
const float SLOW_SPEED = 0.20f;        // Slow before obstacle
const float REVERSE_SPEED = 0.45f;     // Reverse speed
const float AUTO_TURN_SPEED = 0.80f;   // Ultrasonic turning speed

const int REVERSE_TIME = 600;
const int TURN_TIME = 600;
// =========================================================
// VARIABLES
// =========================================================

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


// =========================================================
// HELPER
// =========================================================

static inline float clampf(
  float value,
  float low,
  float high
) {

  if (value < low)
    return low;

  if (value > high)
    return high;

  return value;
}


// =========================================================
// DEADZONE
// =========================================================

static float deadzone(float value) {

  if (fabsf(value) < DEADZONE)
    return 0.0f;

  float sign =
    (value > 0.0f) ? 1.0f : -1.0f;

  return sign *
         (fabsf(value) - DEADZONE) /
         (1.0f - DEADZONE);
}


// =========================================================
// RAMP
// =========================================================

static float ramp(
  float current,
  float target
) {

  float delta =
    target - current;

  if (delta > RAMP_STEP)
    return current + RAMP_STEP;

  if (delta < -RAMP_STEP)
    return current - RAMP_STEP;

  return target;
}


// =========================================================
// MOTOR CONTROL
// =========================================================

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
    (1.0f - MIN_DUTY) *
    fabsf(value);


  duty =
    clampf(
      duty,
      0.0f,
      1.0f
    );


  analogWrite(
    en,
    (int)(duty * PWM_RANGE)
  );
}


// =========================================================
// APPLY MOTOR OUTPUTS
// =========================================================

void applyOutputs(
  float left,
  float right
) {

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

void updateMotors(
  float pitch,
  float roll
) {

  // THROTTLE

  float throttle =
    deadzone(
      clampf(
        pitch / TILT_RANGE,
        -1.0f,
        1.0f
      )
    );


  // STEERING

  float steering =
    deadzone(
      clampf(
        roll / TILT_RANGE,
        -1.0f,
        1.0f
      )
    ) * STEER_GAIN;


  // DIFFERENTIAL MIXING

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


  // RAMP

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


  // APPLY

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


// =========================================================
// ULTRASONIC DISTANCE
// =========================================================

float readDistance()
{
  digitalWrite(
    TRIG_PIN,
    LOW
  );

  delayMicroseconds(3);


  digitalWrite(
    TRIG_PIN,
    HIGH
  );

  delayMicroseconds(10);


  digitalWrite(
    TRIG_PIN,
    LOW
  );


  long duration =
    pulseIn(
      ECHO_PIN,
      HIGH,
      25000
    );


  if (duration == 0)
  {
    return 999.0f;
  }


  float distance =
    duration * 0.0343f / 2.0f;


  return distance;
}
// ==========================================================
// SERVO WRITE
// ==========================================================

void servoWrite(int angle)
{
  angle = constrain(angle, 0, 180);

  int pulseWidth = map(
    angle,
    0,
    180,
    500,
    2500
  );

  digitalWrite(
    SERVO_PIN,
    HIGH
  );

  delayMicroseconds(
    pulseWidth
  );

  digitalWrite(
    SERVO_PIN,
    LOW
  );

  delayMicroseconds(
    20000 - pulseWidth
  );
}


// ==========================================================
// HOLD SERVO
// ==========================================================

void holdServo(int angle)
{
  for (int i = 0; i < 5; i++)
  {
    servoWrite(angle);
  }
}

// =========================================================
// SCAN LEFT
// =========================================================

float scanLeft()
{
  holdServo(SERVO_LEFT);

  delay(150);

  float distance = readDistance();

  Serial.print("LEFT: ");
  Serial.print(distance);
  Serial.println(" cm");

  return distance;
}

// =========================================================
// SCAN RIGHT
// =========================================================

float scanRight()
{
  holdServo(SERVO_RIGHT);

  delay(150);

  float distance = readDistance();

  Serial.print("RIGHT: ");
  Serial.print(distance);
  Serial.println(" cm");

  return distance;
}


// =========================================================
// OBSTACLE CHECK
// =========================================================

bool obstacleDetected()
{
  holdServo(
    SERVO_CENTER
  );

  delay(20);


  float distance =
    readDistance();


  Serial.print(
    "Front: "
  );

  Serial.print(
    distance
  );

  Serial.println(
    " cm"
  );


  return (
    distance <=
    OBSTACLE_DISTANCE
  );
}

// =========================================================
// REVERSE
// =========================================================
void reverseCar()
{
  Serial.println("REVERSING");

  holdServo(SERVO_CENTER);

  applyOutputs(
    REVERSE_SPEED,
    REVERSE_SPEED
  );

  delay(150);

  applyOutputs(
    REVERSE_SPEED,
    REVERSE_SPEED
  );

  delay(REVERSE_TIME - 150);

  stopMotors();

  delay(200);

  Serial.println("REVERSE COMPLETE");
}
// =========================================================
// AUTOMATIC OBSTACLE AVOIDANCE
// =========================================================

void avoidObstacle()
{
  Serial.println("OBSTACLE DETECTED!");

  // -------------------------------------------------------
  // SLOW DOWN FIRST
  // -------------------------------------------------------

  applyOutputs(
    -SLOW_SPEED,
    -SLOW_SPEED
  );

  delay(120);

  // -------------------------------------------------------
  // STOP
  // -------------------------------------------------------

  stopMotors();

  delay(250);


  // -------------------------------------------------------
  // LOOK LEFT
  // -------------------------------------------------------

  float leftDistance = scanLeft();

  Serial.print("LEFT: ");
  Serial.print(leftDistance);
  Serial.println(" cm");


  // -------------------------------------------------------
  // LOOK RIGHT
  // -------------------------------------------------------

  float rightDistance = scanRight();

  Serial.print("RIGHT: ");
  Serial.print(rightDistance);
  Serial.println(" cm");


  // -------------------------------------------------------
  // CENTER SERVO
  // -------------------------------------------------------

  holdServo(SERVO_CENTER);

  delay(150);


  // =======================================================
  // LEFT CLEARER
  // =======================================================

  if ((
    leftDistance > OBSTACLE_DISTANCE &&
    leftDistance > rightDistance
  ))
  {
    Serial.println("TURN LEFT");

    applyOutputs(
      -AUTO_TURN_SPEED,
      AUTO_TURN_SPEED
    );

    delay(TURN_TIME);

    stopMotors();

    delay(150);
  }


  // =======================================================
  // RIGHT CLEARER
  // =======================================================

  else if (
    rightDistance > OBSTACLE_DISTANCE
  )
  {

    Serial.println("TURN RIGHT");

    applyOutputs(
        AUTO_TURN_SPEED,
       -AUTO_TURN_SPEED
    );

    delay(TURN_TIME);

    stopMotors();

    delay(150);
  }


  // =======================================================
  // BOTH SIDES BLOCKED
  // =======================================================

  else if (leftDistance > OBSTACLE_DISTANCE && rightDistance > OBSTACLE_DISTANCE)
  {
    if (i %2==0)
    {
      i=i+1;
      Serial.println("TURN LEFT");

      applyOutputs(
        -AUTO_TURN_SPEED,
        AUTO_TURN_SPEED
      );

      delay(TURN_TIME);

      stopMotors();

      delay(150);
    }
    else {

      Serial.println("TURN RIGHT");

      applyOutputs(
          AUTO_TURN_SPEED,
        -AUTO_TURN_SPEED
      );

      delay(TURN_TIME);

      stopMotors();

      delay(150);
    }

  }
  else
  {
    Serial.println("BOTH SIDES BLOCKED");

    // Reverse properly
    reverseCar();

    // After reversing, turn right
    Serial.println("TURN RIGHT AFTER REVERSE");

    applyOutputs(
       AUTO_SPEED,
      -AUTO_SPEED
    );

    delay(TURN_TIME + 100);

    stopMotors();

    delay(200);
  }
}
// =========================================================
// WIFI STATUS
// =========================================================

bool stationsConnected() {

  return
    WiFi.softAPgetStationNum()
    > 0;
}


// =========================================================
// LED STATUS
// =========================================================

void updateLed() {

  if (
    millis() -
    lastDataMs < 1000
  ) {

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


  if (
    millis() -
    lastBlink >=
    blinkRate
  ) {

    lastBlink =
      millis();

    ledOn =
      !ledOn;

    digitalWrite(
      LED_BUILTIN,
      ledOn
      ? HIGH
      : LOW
    );
  }
}


// =========================================================
// PARSING
// =========================================================

bool parseLine(char* raw) {

  // Convert comma/tab to spaces

  for (
    char* p = raw;
    *p;
    p++
  ) {

    if (
      *p == ',' ||
      *p == '\t'
    )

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

    if (count >= 3)
      return false;


    char* end = nullptr;


    float value =
      strtof(
        piece,
        &end
      );


    if (
      end == piece ||
      *end != '\0'
    ) {

      return false;
    }


    values[count++] =
      value;
  }


  if (count != 3)
    return false;


  gx = values[0];
  gy = values[1];
  gz = values[2];


  return true;
}


// =========================================================
// USE DATA
// =========================================================

void handleReading() {

  lastDataMs =
    millis();

  motorsStopped =
    false;


  // gx = roll
  // gy = pitch

  updateMotors(
    gy,
    gx
  );


  Serial.print(
    "gx="
  );

  Serial.print(
    gx,
    2
  );


  Serial.print(
    " gy="
  );

  Serial.print(
    gy,
    2
  );


  Serial.print(
    " gz="
  );

  Serial.print(
    gz,
    2
  );


  Serial.print(
    " | L="
  );

  Serial.print(
    leftOut,
    2
  );


  Serial.print(
    " R="
  );

  Serial.println(
    rightOut,
    2
  );
}


// =========================================================
// RECEIVE UDP PACKETS
// =========================================================

void drainPackets() {

  char newest[48];

  bool haveNewest =
    false;


  IPAddress sender;

  uint16_t senderPort =
    0;

  bool haveSender =
    false;


  int size;


  // Read all waiting packets

  while (
    (size =
      udp.parsePacket()) > 0
  ) {

    char buffer[128];


    int received =
      udp.read(
        buffer,
        sizeof(buffer) - 1
      );


    if (received < 0)
      received = 0;


    buffer[received] =
      '\0';


    // Remember sender

    sender =
      udp.remoteIP();


    senderPort =
      udp.remotePort();


    haveSender =
      true;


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


      haveNewest =
        true;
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
// SETUP
// =========================================================

void setup() {

  Serial.begin(115200);

  delay(200);

  pinMode(SW2, INPUT_PULLUP);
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
  // ULTRASONIC
  // -------------------------------------------------------

  pinMode(
    TRIG_PIN,
    OUTPUT
  );

  pinMode(
    ECHO_PIN,
    INPUT
  );


  digitalWrite(
    TRIG_PIN,
    LOW
  );


  // -------------------------------------------------------
  // SERVO
  // -------------------------------------------------------
  pinMode(
    SERVO_PIN,
    OUTPUT
  );

  holdServo(
    SERVO_CENTER
  );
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
    IPAddress(
      0,
      0,
      0,
      0
    )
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


  lastDataMs =
    millis();

  lastBlink =
    millis();


#if BENCH_TEST

  testMotors();

#endif
}


// =========================================================
// LOOP
// =========================================================

void loop()
{
  // Read switch
  bool ultrasonicMode = (digitalRead(SW2) == LOW);


  // =====================================================
  // REMOTE MODE
  // =====================================================

  if (!ultrasonicMode)
  {
    // Receive ESP-01 data
    drainPackets();

    // Safety timeout
    if (
      !motorsStopped &&
      millis() - lastDataMs > LINK_TIMEOUT_MS
    )
    {
      stopMotors();
      motorsStopped = true;

      Serial.println("REMOTE TIMEOUT");
    }
  }


  // =====================================================
  // ULTRASONIC AUTONOMOUS MODE
  // =====================================================

  else
  {
    // Ignore remote commands

    motorsStopped = false;


    // Check front

    float distance = readDistance();


    Serial.print("AUTO MODE | Distance: ");
    Serial.print(distance);
    Serial.println(" cm");


    // ---------------------------------------------------
    // CLEAR PATH
    // ---------------------------------------------------

    if (distance > OBSTACLE_DISTANCE)
    {
      // Drive forward

      applyOutputs(
        -AUTO_SPEED,
        -AUTO_SPEED
      );
    }


    // ---------------------------------------------------
    // OBSTACLE
    // ---------------------------------------------------

    else
    {
      avoidObstacle();
    }
  }


  // =====================================================
  // LED
  // =====================================================

  updateLed();


  delay(50);
}