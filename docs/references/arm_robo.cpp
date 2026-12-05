#include <DabbleESP32.h>
#include <ESP32Servo.h>

// 4WD Motor Driver Pins
const int motorFL1 = 14, motorFL2 = 27; // Front-Left
const int motorFR1 = 26, motorFR2 = 25; // Front-Right
const int motorBL1 = 33, motorBL2 = 32; // Back-Left
const int motorBR1 = 13, motorBR2 = 12; // Back-Right

// Arm & Gripper Servo Pins
const int baseServoPin1   = 4;
const int baseServoPin2   = 5;
const int gripperServoPin = 18;

Servo baseServo1, baseServo2, gripperServo;

int armPos     = 90; // Neutral starting arm angle
int gripperPos = 90; // Neutral starting gripper angle

void setup() {
  Serial.begin(115200);
  Dabble.begin("ESP32-BOT"); // Bluetooth device name in Dabble App

  // Attach servos
  baseServo1.attach(baseServoPin1);
  baseServo2.attach(baseServoPin2);
  gripperServo.attach(gripperServoPin);

  // Configure motor pins
  pinMode(motorFL1, OUTPUT); pinMode(motorFL2, OUTPUT);
  pinMode(motorFR1, OUTPUT); pinMode(motorFR2, OUTPUT);
  pinMode(motorBL1, OUTPUT); pinMode(motorBL2, OUTPUT);
  pinMode(motorBR1, OUTPUT); pinMode(motorBR2, OUTPUT);

  stopMotors();

  // Set initial servo positions
  baseServo1.write(armPos);
  baseServo2.write(armPos);
  gripperServo.write(gripperPos);
}

void loop() {
  Dabble.processInput(); // Fetch latest Bluetooth commands from Dabble Gamepad

  // 4WD Chassis Movement (D-Pad)
  if (GamePad.isUpPressed())         moveForward();
  else if (GamePad.isDownPressed())  moveBackward();
  else if (GamePad.isLeftPressed())  turnLeft();
  else if (GamePad.isRightPressed()) turnRight();
  else                               stopMotors();

  // Arm Elevation Control (Square = Up, Circle = Down)
  if (GamePad.isSquarePressed()) moveArmUp();
  if (GamePad.isCirclePressed()) moveArmDown();

  // 3D-Printed Gear Gripper Control (Triangle = Open, Cross = Close)
  if (GamePad.isTrianglePressed()) gripOpen();
  if (GamePad.isCrossPressed())    gripClose();

  delay(20); // Small debounce delay for smooth servo stepping
}

// ==================== 4WD Movement Functions ====================
void moveForward() {
  setMotor(HIGH, LOW, HIGH, LOW, HIGH, LOW, HIGH, LOW);
}

void moveBackward() {
  setMotor(LOW, HIGH, LOW, HIGH, LOW, HIGH, LOW, HIGH);
}

void turnLeft() {
  setMotor(LOW, HIGH, HIGH, LOW, LOW, HIGH, HIGH, LOW);
}

void turnRight() {
  setMotor(HIGH, LOW, LOW, HIGH, HIGH, LOW, LOW, HIGH);
}

void stopMotors() {
  setMotor(LOW, LOW, LOW, LOW, LOW, LOW, LOW, LOW);
}

void setMotor(int fl1, int fl2, int fr1, int fr2, int bl1, int bl2, int br1, int br2) {
  digitalWrite(motorFL1, fl1); digitalWrite(motorFL2, fl2);
  digitalWrite(motorFR1, fr1); digitalWrite(motorFR2, fr2);
  digitalWrite(motorBL1, bl1); digitalWrite(motorBL2, bl2);
  digitalWrite(motorBR1, br1); digitalWrite(motorBR2, br2);
}

// ==================== Arm & Gripper Servo Functions ====================
void moveArmUp() {
  armPos = constrain(armPos - 5, 0, 180);
  baseServo1.write(armPos);
  baseServo2.write(armPos);
}

void moveArmDown() {
  armPos = constrain(armPos + 5, 0, 180);
  baseServo1.write(armPos);
  baseServo2.write(armPos);
}

void gripOpen() {
  gripperPos = constrain(gripperPos - 5, 0, 180);
  gripperServo.write(gripperPos);
}

void gripClose() {
  gripperPos = constrain(gripperPos + 5, 0, 180);
  gripperServo.write(gripperPos);
}