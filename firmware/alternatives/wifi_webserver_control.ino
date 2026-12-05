/**
 * @file wifi_webserver_control.ino
 * @brief Alternative Backup Firmware — ESP32 Soft-AP HTTP Web Controller (192.168.4.1)
 *
 * Team: Robo Regulate — 4WD Pick-and-Place Robotic Manipulator
 * Purpose:
 *   Standalone Wi-Fi Access Point (Soft-AP) HTTP web server backup control mode.
 *   Useful for testing/competition fallback if Bluetooth pairing experiences
 *   interference or if the Dabble mobile app is unavailable.
 *
 * Usage:
 *   1. Flash this sketch to ESP32 DevKit V1 (requires built-in ESP32 WiFi + WebServer + ESP32Servo).
 *   2. Connect phone/laptop to Wi-Fi SSID: "RoboRegulate-AP" (Pass: "roboregulate25").
 *   3. Open browser at http://192.168.4.1 and monitor Serial @ 115200 baud for debug telemetry.
 */

#include <WiFi.h>
#include <WebServer.h>
#include <ESP32Servo.h>

// ==================== Soft-AP Wi-Fi Configuration ====================
const char* AP_SSID     = "RoboRegulate-AP";
const char* AP_PASSWORD = "roboregulate25";
WebServer server(80);

// ==================== 4WD Motor Driver Pin Mapping (L298N) ====================
const int motorFL1 = 14, motorFL2 = 27; // Front-Left
const int motorFR1 = 26, motorFR2 = 25; // Front-Right
const int motorBL1 = 33, motorBL2 = 32; // Back-Left
const int motorBR1 = 13, motorBR2 = 12; // Back-Right

// ==================== Arm & Gripper Servo Pin Mapping ====================
const int baseServoPin1   = 4;
const int baseServoPin2   = 5;
const int gripperServoPin = 18;

Servo baseServo1;
Servo baseServo2;
Servo gripperServo;

const int SERVO_STEP_DEG = 5;
const int SERVO_MIN_DEG  = 0;
const int SERVO_MAX_DEG  = 180;

int armPos     = 90;
int gripperPos = 90;

// ==================== Embedded Mobile-Friendly Control UI ====================
const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0, user-scalable=no">
  <title>Robo Regulate — Wi-Fi Controller</title>
  <style>
    body { font-family: system-ui, sans-serif; background: #0f172a; color: #f8fafc; text-align: center; margin: 0; padding: 16px; }
    h1 { font-size: 1.25rem; margin-bottom: 4px; }
    p { font-size: 0.85rem; color: #94a3b8; margin-top: 0; }
    .section { background: #1e293b; border-radius: 12px; padding: 14px; margin: 12px auto; max-width: 340px; }
    .grid { display: grid; grid-template-columns: repeat(3, 1fr); gap: 8px; }
    button { background: #2563eb; color: #fff; border: none; border-radius: 10px; padding: 16px 8px; font-size: 1rem; font-weight: 600; touch-action: manipulation; cursor: pointer; }
    button:active { background: #1d4ed8; transform: scale(0.97); }
    .stop { background: #dc2626; }
    .arm { background: #d97706; }
    .grip { background: #059669; }
    .row { display: flex; gap: 10px; justify-content: center; }
    .row button { flex: 1; }
    #status { margin-top: 10px; font-family: monospace; font-size: 0.85rem; color: #38bdf8; }
  </style>
</head>
<body>
  <h1>Robo Regulate — 4WD Arm Bot</h1>
  <p>Soft-AP Backup Controller (192.168.4.1)</p>

  <div class="section">
    <div class="grid">
      <div></div>
      <button onpointerdown="cmd('/move?dir=forward')" onpointerup="cmd('/move?dir=stop')" onpointerleave="cmd('/move?dir=stop')">FWD</button>
      <div></div>
      <button onpointerdown="cmd('/move?dir=left')" onpointerup="cmd('/move?dir=stop')" onpointerleave="cmd('/move?dir=stop')">LEFT</button>
      <button class="stop" onclick="cmd('/move?dir=stop')">STOP</button>
      <button onpointerdown="cmd('/move?dir=right')" onpointerup="cmd('/move?dir=stop')" onpointerleave="cmd('/move?dir=stop')">RIGHT</button>
      <div></div>
      <button onpointerdown="cmd('/move?dir=backward')" onpointerup="cmd('/move?dir=stop')" onpointerleave="cmd('/move?dir=stop')">BACK</button>
      <div></div>
    </div>
  </div>

  <div class="section">
    <div class="row">
      <button class="arm" onclick="cmd('/arm?dir=up')">Arm Up (-5°)</button>
      <button class="arm" onclick="cmd('/arm?dir=down')">Arm Down (+5°)</button>
    </div>
  </div>

  <div class="section">
    <div class="row">
      <button class="grip" onclick="cmd('/grip?dir=open')">Grip Open (-5°)</button>
      <button class="grip" onclick="cmd('/grip?dir=close')">Grip Close (+5°)</button>
    </div>
  </div>

  <div id="status">Ready</div>

  <script>
    async function cmd(path) {
      try {
        const res = await fetch(path);
        const text = await res.text();
        document.getElementById('status').innerText = text;
      } catch (e) {
        document.getElementById('status').innerText = 'Connection error';
      }
    }
  </script>
</body>
</html>
)rawliteral";

// ==================== Hardware Control Helpers ====================

void setMotor(int fl1, int fl2, int fr1, int fr2, int bl1, int bl2, int br1, int br2) {
  digitalWrite(motorFL1, fl1); digitalWrite(motorFL2, fl2);
  digitalWrite(motorFR1, fr1); digitalWrite(motorFR2, fr2);
  digitalWrite(motorBL1, bl1); digitalWrite(motorBL2, bl2);
  digitalWrite(motorBR1, br1); digitalWrite(motorBR2, br2);
}

void moveForward()  { setMotor(HIGH, LOW, HIGH, LOW, HIGH, LOW, HIGH, LOW); }
void moveBackward() { setMotor(LOW, HIGH, LOW, HIGH, LOW, HIGH, LOW, HIGH); }
void turnLeft()     { setMotor(LOW, HIGH, HIGH, LOW, LOW, HIGH, HIGH, LOW); }
void turnRight()    { setMotor(HIGH, LOW, LOW, HIGH, HIGH, LOW, LOW, HIGH); }
void stopMotors()   { setMotor(LOW, LOW, LOW, LOW, LOW, LOW, LOW, LOW); }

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

// ==================== HTTP Route Handlers + Telemetry ====================

void logTelemetry(const char* subsystem, const String& action) {
  Serial.printf("[TELEMETRY] Client=%s | %s=%s | Arm=%d deg | Gripper=%d deg\n",
                server.client().remoteIP().toString().c_str(),
                subsystem,
                action.c_str(),
                armPos,
                gripperPos);
}

void handleRoot() {
  Serial.printf("[HTTP] GET / from %s\n", server.client().remoteIP().toString().c_str());
  server.send(200, "text/html", INDEX_HTML);
}

void handleMove() {
  String dir = server.arg("dir");
  if (dir == "forward")       moveForward();
  else if (dir == "backward") moveBackward();
  else if (dir == "left")     turnLeft();
  else if (dir == "right")    turnRight();
  else {
    dir = "stop";
    stopMotors();
  }
  logTelemetry("DRIVE", dir);
  server.send(200, "text/plain", "Drive: " + dir);
}

void handleArm() {
  String dir = server.arg("dir");
  if (dir == "up")        moveArmUp();
  else if (dir == "down") moveArmDown();
  logTelemetry("ARM", dir);
  server.send(200, "text/plain", "Arm: " + String(armPos) + " deg");
}

void handleGrip() {
  String dir = server.arg("dir");
  if (dir == "open")       gripOpen();
  else if (dir == "close") gripClose();
  logTelemetry("GRIPPER", dir);
  server.send(200, "text/plain", "Gripper: " + String(gripperPos) + " deg");
}

void setup() {
  Serial.begin(115200);
  delay(200);

  // Attach servos and initialize safe neutral positions
  baseServo1.attach(baseServoPin1);
  baseServo2.attach(baseServoPin2);
  gripperServo.attach(gripperServoPin);
  baseServo1.write(armPos);
  baseServo2.write(armPos);
  gripperServo.write(gripperPos);

  // Configure motor driver pins
  pinMode(motorFL1, OUTPUT); pinMode(motorFL2, OUTPUT);
  pinMode(motorFR1, OUTPUT); pinMode(motorFR2, OUTPUT);
  pinMode(motorBL1, OUTPUT); pinMode(motorBL2, OUTPUT);
  pinMode(motorBR1, OUTPUT); pinMode(motorBR2, OUTPUT);
  stopMotors();

  // Start Soft-AP Wi-Fi network (default gateway IP: 192.168.4.1)
  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASSWORD);
  IPAddress apIP = WiFi.softAPIP();

  Serial.println("==========================================");
  Serial.println("[BOOT] Robo Regulate Soft-AP Web Server");
  Serial.printf("[WIFI] SSID: %s | Password: %s\n", AP_SSID, AP_PASSWORD);
  Serial.printf("[WIFI] Control URL: http://%s\n", apIP.toString().c_str());
  Serial.println("==========================================");

  server.on("/", handleRoot);
  server.on("/move", handleMove);
  server.on("/arm", handleArm);
  server.on("/grip", handleGrip);
  server.begin();
}

void loop() {
  server.handleClient();
}
