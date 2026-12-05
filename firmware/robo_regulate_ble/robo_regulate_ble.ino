/**
 * @file robo_regulate_ble.ino
 * @brief Primary Competition Firmware — Wireless 4WD Pick-and-Place Robotic Manipulator
 *
 * Team: Robo Regulate (3rd Place — Control Craft, Srijan '25, Jadavpur University)
 * Target MCU: ESP32 DevKit V1 (30-pin / 38-pin)
 * Wireless Stack: Bluetooth Classic / BLE via DabbleESP32 ("ESP32-BOT")
 * Actuators:
 *   - 4x 12V DC Gear Motors via L298N Dual H-Bridge Driver(s) (ENA/ENB jumpers installed)
 *   - 2x Synchronized Base Arm Servos (GPIO 4 & GPIO 5)
 *   - 1x 3D-Printed Spur-Gear Gripper Servo (GPIO 18)
 *
 * Required Libraries:
 *   - DabbleESP32 (STEMpedia)
 *   - ESP32Servo (Kevin Harrington / John K. Bennett) — required instead of AVR <Servo.h>
 */

#include <DabbleESP32.h>
#include <ESP32Servo.h>

// ==================== 4WD Motor Driver Pin Mapping (L298N) ====================
const int motorFL1 = 14, motorFL2 = 27; // Front-Left Motor (IN1 / IN2)
const int motorFR1 = 26, motorFR2 = 25; // Front-Right Motor (IN3 / IN4)
const int motorBL1 = 33, motorBL2 = 32; // Back-Left Motor (IN1 / IN2)
const int motorBR1 = 13, motorBR2 = 12; // Back-Right Motor (IN3 / IN4)

// ==================== Arm & Gripper Servo Pin Mapping (50Hz PWM) ====================
const int baseServoPin1   = 4;  // Left base arm servo
const int baseServoPin2   = 5;  // Right base arm servo (mounted opposite, driven in sync)
const int gripperServoPin = 18; // Central spur-gear pinion servo

Servo baseServo1;
Servo baseServo2;
Servo gripperServo;

// ==================== Joint State & Stepping Configuration ====================
const int SERVO_STEP_DEG = 5;   // Incremental step per button cycle for smooth motion
const int SERVO_MIN_DEG  = 0;
const int SERVO_MAX_DEG  = 180;

int armPos     = 90; // Neutral starting arm elevation angle (degrees)
int gripperPos = 90; // Neutral starting gripper angle (degrees)

// Forward declarations
void moveForward();
void moveBackward();
void turnLeft();
void turnRight();
void stopMotors();
void setMotor(int fl1, int fl2, int fr1, int fr2, int bl1, int bl2, int br1, int br2);
void moveArmUp();
void moveArmDown();
void gripOpen();
void gripClose();

void setup() {
  Serial.begin(115200);
  Dabble.begin("ESP32-BOT"); // Broadcast name shown in the Dabble smartphone app

  // Attach 50Hz PWM servo channels
  baseServo1.attach(baseServoPin1);
  baseServo2.attach(baseServoPin2);
  gripperServo.attach(gripperServoPin);

  // Configure all 8 H-bridge direction pins as digital outputs
  pinMode(motorFL1, OUTPUT); pinMode(motorFL2, OUTPUT);
  pinMode(motorFR1, OUTPUT); pinMode(motorFR2, OUTPUT);
  pinMode(motorBL1, OUTPUT); pinMode(motorBL2, OUTPUT);
  pinMode(motorBR1, OUTPUT); pinMode(motorBR2, OUTPUT);

  // Ensure chassis is stationary at boot before enabling actuators
  stopMotors();

  // Initialize manipulator joints to safe neutral positions
  baseServo1.write(armPos);
  baseServo2.write(armPos);
  gripperServo.write(gripperPos);

  Serial.println("[BOOT] Robo Regulate ESP32-BOT ready. Pair via Dabble App.");
}

void loop() {
  // Poll latest Bluetooth GamePad frame from Dabble app
  Dabble.processInput();

  // 1. 4WD Differential Skid-Steer Chassis Control (D-Pad)
  if (GamePad.isUpPressed())         moveForward();
  else if (GamePad.isDownPressed())  moveBackward();
  else if (GamePad.isLeftPressed())  turnLeft();
  else if (GamePad.isRightPressed()) turnRight();
  else                               stopMotors();

  // 2. Dual-Servo Synchronized Arm Elevation (Square = Up, Circle = Down)
  if (GamePad.isSquarePressed()) moveArmUp();
  if (GamePad.isCirclePressed()) moveArmDown();

  // 3. 3D-Printed Spur-Gear Gripper Control (Triangle = Open, Cross = Close)
  if (GamePad.isTrianglePressed()) gripOpen();
  if (GamePad.isCrossPressed())    gripClose();

  delay(20); // 50Hz control loop cadence / debounce for predictable servo stepping
}

// ==================== 4WD Skid-Steer Movement Functions ====================

void moveForward() {
  // All four wheels driven forward
  setMotor(HIGH, LOW, HIGH, LOW, HIGH, LOW, HIGH, LOW);
}

void moveBackward() {
  // All four wheels driven in reverse
  setMotor(LOW, HIGH, LOW, HIGH, LOW, HIGH, LOW, HIGH);
}

void turnLeft() {
  // Zero-radius spot turn left: left-side reverse, right-side forward
  setMotor(LOW, HIGH, HIGH, LOW, LOW, HIGH, HIGH, LOW);
}

void turnRight() {
  // Zero-radius spot turn right: left-side forward, right-side reverse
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
  armPos = constrain(armPos - SERVO_STEP_DEG, SERVO_MIN_DEG, SERVO_MAX_DEG);
  baseServo1.write(armPos);
  baseServo2.write(armPos);
}

void moveArmDown() {
  armPos = constrain(armPos + SERVO_STEP_DEG, SERVO_MIN_DEG, SERVO_MAX_DEG);
  baseServo1.write(armPos);
  baseServo2.write(armPos);
}

void gripOpen() {
  gripperPos = constrain(gripperPos - SERVO_STEP_DEG, SERVO_MIN_DEG, SERVO_MAX_DEG);
  gripperServo.write(gripperPos);
}

void gripClose() {
  gripperPos = constrain(gripperPos + SERVO_STEP_DEG, SERVO_MIN_DEG, SERVO_MAX_DEG);
  gripperServo.write(gripperPos);
}
