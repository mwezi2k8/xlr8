/*
  ==========================================================
       PICO W - ULTRASONIC OBSTACLE AVOIDANCE
       HC-SR04 + SG90 + L298N
  ==========================================================

  L298N:
    ENA -> GP8
    ENB -> GP9
    IN1 -> GP10
    IN2 -> GP11
    IN3 -> GP12
    IN4 -> GP14

  HC-SR04:
    TRIG -> GP15
    ECHO -> GP16

  SG90:
    SIGNAL -> GP17
*/


// ==========================================================
// MOTOR PINS
// ==========================================================

const int LEFT_EN  = 8;
const int RIGHT_EN = 9;

const int LEFT_IN1 = 10;
const int LEFT_IN2 = 11;

const int RIGHT_IN1 = 12;
const int RIGHT_IN2 = 14;


// ==========================================================
// ULTRASONIC
// ==========================================================

const int TRIG_PIN = 15;
const int ECHO_PIN = 16;


// ==========================================================
// SERVO
// ==========================================================

const int SERVO_PIN = 17;


// ==========================================================
// SETTINGS
// ==========================================================

// Car driving speed
const int DRIVE_SPEED = 155;

// Turning speed
const int TURN_SPEED = 180;

// Distance at which the car considers something an obstacle
const int OBSTACLE_DISTANCE = 25;

// Distance considered safe
const int SAFE_DISTANCE = 30;


// ==========================================================
// MOTOR SETUP
// ==========================================================

void setupMotors()
{
  pinMode(LEFT_EN, OUTPUT);
  pinMode(RIGHT_EN, OUTPUT);

  pinMode(LEFT_IN1, OUTPUT);
  pinMode(LEFT_IN2, OUTPUT);

  pinMode(RIGHT_IN1, OUTPUT);
  pinMode(RIGHT_IN2, OUTPUT);

  stopMotors();
}


// ==========================================================
// LEFT MOTOR
// ==========================================================

void leftMotor(int speed)
{
  speed = constrain(speed, -255, 255);

  if (speed > 0)
  {
    digitalWrite(LEFT_IN1, HIGH);
    digitalWrite(LEFT_IN2, LOW);
    analogWrite(LEFT_EN, speed);
  }

  else if (speed < 0)
  {
    digitalWrite(LEFT_IN1, LOW);
    digitalWrite(LEFT_IN2, HIGH);
    analogWrite(LEFT_EN, -speed);
  }

  else
  {
    digitalWrite(LEFT_IN1, LOW);
    digitalWrite(LEFT_IN2, LOW);
    analogWrite(LEFT_EN, 0);
  }
}


// ==========================================================
// RIGHT MOTOR
// ==========================================================

void rightMotor(int speed)
{
  speed = constrain(speed, -255, 255);

  if (speed > 0)
  {
    digitalWrite(RIGHT_IN1, HIGH);
    digitalWrite(RIGHT_IN2, LOW);
    analogWrite(RIGHT_EN, speed);
  }

  else if (speed < 0)
  {
    digitalWrite(RIGHT_IN1, LOW);
    digitalWrite(RIGHT_IN2, HIGH);
    analogWrite(RIGHT_EN, -speed);
  }

  else
  {
    digitalWrite(RIGHT_IN1, LOW);
    digitalWrite(RIGHT_IN2, LOW);
    analogWrite(RIGHT_EN, 0);
  }
}


// ==========================================================
// DRIVE
// ==========================================================
void drive(int leftSpeed, int rightSpeed)
{
  // Reverse both motor directions
  leftMotor(-leftSpeed);
  rightMotor(-rightSpeed);
}
// ==========================================================
// STOP
// ==========================================================

void stopMotors()
{
  leftMotor(0);
  rightMotor(0);
}


// ==========================================================
// SERVO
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

  digitalWrite(SERVO_PIN, HIGH);

  delayMicroseconds(pulseWidth);

  digitalWrite(SERVO_PIN, LOW);

  delayMicroseconds(20000 - pulseWidth);
}


// ==========================================================
// KEEP SERVO AT ANGLE
// ==========================================================

void holdServo(int angle)
{
  for (int i = 0; i < 5; i++)
  {
    servoWrite(angle);
  }
}


// ==========================================================
// ULTRASONIC DISTANCE
// ==========================================================

long getDistance()
{
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);

  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);

  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(
    ECHO_PIN,
    HIGH,
    30000
  );

  if (duration == 0)
  {
    return 400;
  }

  long distance =
    duration * 0.0343 / 2;

  return distance;
}


// ==========================================================
// LOOK LEFT
// ==========================================================

long lookLeft()
{
  holdServo(150);

  delay(150);

  long distance = getDistance();

  Serial.print("LEFT: ");
  Serial.print(distance);
  Serial.println(" cm");

  return distance;
}


// ==========================================================
// LOOK RIGHT
// ==========================================================

long lookRight()
{
  holdServo(30);

  delay(150);

  long distance = getDistance();

  Serial.print("RIGHT: ");
  Serial.print(distance);
  Serial.println(" cm");

  return distance;
}


// ==========================================================
// TURN LEFT
// ==========================================================
void turnLeft()
{
  Serial.println("TURNING LEFT");

  drive(
     TURN_SPEED,
    -TURN_SPEED
  );

  delay(400);

  stopMotors();
}

// ==========================================================
// TURN RIGHT
// ==========================================================

void turnRight()
{
  Serial.println("TURNING RIGHT");

  drive(
    -TURN_SPEED,
     TURN_SPEED
  );

  delay(400);

  stopMotors();
}


// ==========================================================
// REVERSE
// ==========================================================

void reverseCar()
{
  Serial.println("REVERSING");

  drive(
    -DRIVE_SPEED,
    -DRIVE_SPEED
  );

  delay(400);

  stopMotors();
}


// ==========================================================
// OBSTACLE AVOIDANCE
// ==========================================================

void obstacleAvoidance()
{
  // Keep sensor facing forward

  holdServo(90);

  delay(30);


  // Measure front

  long frontDistance =
    getDistance();


  Serial.print("FRONT: ");
  Serial.print(frontDistance);
  Serial.println(" cm");


  // ========================================================
  // FRONT CLEAR
  // ========================================================

  if (frontDistance > SAFE_DISTANCE)
  {
    Serial.println("FORWARD");

    drive(
      DRIVE_SPEED,
      DRIVE_SPEED
    );

    return;
  }


  // ========================================================
  // OBSTACLE FOUND
  // ========================================================

  Serial.println("OBSTACLE!");

  stopMotors();

  delay(200);


  // ========================================================
  // SCAN LEFT
  // ========================================================

  long leftDistance =
    lookLeft();


  // ========================================================
  // SCAN RIGHT
  // ========================================================

  long rightDistance =
    lookRight();


  // Return sensor to center

  holdServo(90);


  // ========================================================
  // CHOOSE DIRECTION
  // ========================================================

  if (
    leftDistance > OBSTACLE_DISTANCE &&
    leftDistance > rightDistance
  )
  {
    turnLeft();
  }

  else if (
    rightDistance > OBSTACLE_DISTANCE
  )
  {
    turnRight();
  }

  else
  {
    // Both directions blocked

    reverseCar();

    // After reversing, turn right

    turnRight();
  }
}


// ==========================================================
// SETUP
// ==========================================================

void setup()
{
  Serial.begin(115200);

  delay(1000);

  Serial.println();
  Serial.println("=================================");
  Serial.println("PICO W ULTRASONIC ROBOT");
  Serial.println("=================================");


  // Motor setup

  setupMotors();


  // Ultrasonic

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


  // Servo

  pinMode(
    SERVO_PIN,
    OUTPUT
  );


  // Center servo

  holdServo(90);


  Serial.println("Robot ready!");
}


// ==========================================================
// LOOP
// ==========================================================

void loop()
{
  obstacleAvoidance();

  delay(50);
}