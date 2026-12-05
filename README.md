# Wireless 4WD Pick-and-Place Robotic Manipulator

> **🏆 Competition Achievement:** **3rd Place — Control Craft**  
> **Team Robo Regulate** · **Srijan '25** (Annual Techno-Management Fest of **Jadavpur University**, April 17–20, 2025)

A wireless **ESP32-powered 4WD skid-steer pick-and-place robot** featuring an **8-channel L298N differential drive chassis**, a **dual-servo synchronized manipulator arm**, and a **3D-printed spur-gear gripper**, controlled wirelessly over Bluetooth via the **Dabble Gamepad** mobile app (`ESP32-BOT`) with an alternative **Wi-Fi Soft-AP HTTP web controller** (`192.168.4.1`) for backup operation.

---

## System Architecture

```mermaid
flowchart LR
    Phone["Smartphone (Dabble App / Browser)"] -->|"Bluetooth BLE (ESP32-BOT) or Wi-Fi Soft-AP"| ESP32["ESP32 DevKit V1"]
    LiPo["3S LiPo Battery (11.1V–12.6V)"] -->|"+12V & GND"| L298N["L298N H-Bridge Driver(s) + 7805 5V Reg"]
    L298N -->|"5V Power Bus + Common GND"| ESP32
    L298N -->|"5V VCC Rail + Common GND"| Servos["3x Manipulator Servos"]
    ESP32 -->|"8-Pin Direction Logic (GPIOs 14,27,26,25,33,32,13,12)"| L298N
    L298N -->|"OUT A-D (Full Torque)"| Motors["4x 12V DC Gear Motors (FL, FR, BL, BR)"]
    ESP32 -->|"50Hz PWM (GPIOs 4, 5)"| Arm["Dual Base Servos (Corrugated Boom)"]
    ESP32 -->|"50Hz PWM (GPIO 18)"| Gripper["Gripper Servo (3D-Printed Spur-Gear Claw)"]
```

---

## Hardware Schematic

<p align="center">
  <img src="docs/circuit_diagram.svg" alt="ESP32 4WD Pick-and-Place Arm Robot Hardware Schematic" width="100%">
</p>

For detailed terminal-by-terminal wiring and brown-out mitigation notes, see [`docs/pinout_and_wiring.md`](docs/pinout_and_wiring.md).  
For mechanical kinematics and field debugging fixes, see [`docs/mechanics_and_troubleshooting.md`](docs/mechanics_and_troubleshooting.md).

---

## Bill of Materials (BOM)

| Qty | Component | Specification / Role |
| :-: | :--- | :--- |
| 1 | **ESP32 DevKit V1** | 30-pin / 38-pin microcontroller with built-in Bluetooth & Wi-Fi |
| 1–2 | **L298N Dual H-Bridge Motor Driver** | 4-channel motor drive (`ENA`/`ENB` jumpers installed) + onboard `7805` 5V regulator |
| 4 | **BO / DC Gear Motors + Wheels** | `12V`, `150–300 RPM` with rubber-gripped wheels (4WD skid-steer setup) |
| 2 | **High-Torque Arm Base Servos** | Standard servos (e.g., MG995 / MG996R) mounted opposing on arm pivot (`GPIO 4`, `GPIO 5`) |
| 1 | **Gripper Servo** | Micro/Standard servo (e.g., SG90 / MG90S) driving central spur-gear pinion (`GPIO 18`) |
| 1 | **3D-Printed Spur-Gear Gripper** | 1 central driving pinion meshing with 2 interlocking jaw gears |
| 1 | **Arm Linkage & Chassis** | Rigid base plate + lightweight corrugated cardboard arm boom |
| 1 | **3S LiPo Battery + Jumpers** | `11.1V – 12.6V` main power pack + Male/Female jumper wiring |

---

## GPIO Pinout & Dabble Controller Mapping

### Hardware Pinout

| Subsystem | Channel / Joint | ESP32 GPIO | Notes |
| :--- | :--- | :---: | :--- |
| **4WD Drive** | Front-Left (`motorFL1`, `motorFL2`) | `14`, `27` | Left rail (sync with BL) |
| **4WD Drive** | Front-Right (`motorFR1`, `motorFR2`) | `26`, `25` | Right rail (sync with BR) |
| **4WD Drive** | Back-Left (`motorBL1`, `motorBL2`) | `33`, `32` | Left rail (sync with FL) |
| **4WD Drive** | Back-Right (`motorBR1`, `motorBR2`) | `13`, `12` | Right rail (sync with FR) |
| **Manipulator Arm** | Base Servo 1 (`baseServoPin1`) | `4` | Opposing dual-servo lift (50Hz PWM) |
| **Manipulator Arm** | Base Servo 2 (`baseServoPin2`) | `5` | Opposing dual-servo lift (50Hz PWM) |
| **End-Effector** | Gripper Servo (`gripperServoPin`) | `18` | 3D-printed spur-gear pinion (50Hz PWM) |

### Dabble Gamepad Controls (`ESP32-BOT`)

| Dabble Button | Action | Behavior |
| :--- | :--- | :--- |
| **D-Pad Up / Down** | `moveForward()` / `moveBackward()` | All 4 wheels driven forward / reverse |
| **D-Pad Left / Right** | `turnLeft()` / `turnRight()` | Zero-radius differential spot turn |
| **D-Pad Released** | `stopMotors()` | All H-bridge outputs `LOW` |
| **Square / Circle** | `moveArmUp()` / `moveArmDown()` | Dual-servo synchronized elevation (`±5°`, `0°–180°`) |
| **Triangle / Cross** | `gripOpen()` / `gripClose()` | Symmetric spur-gear claw open / close (`±5°`, `0°–180°`) |

---

## Repository Structure

```text
arm_robo/
├── firmware/
│   ├── robo_regulate_ble/
│   │   └── robo_regulate_ble.ino         # Primary competition Dabble BLE firmware
│   └── alternatives/
│       └── wifi_webserver_control.ino    # Backup Soft-AP HTTP web server (192.168.4.1)
├── docs/
│   ├── circuit_diagram.svg               # Self-contained hardware schematic
│   ├── pinout_and_wiring.md              # Point-to-point wiring & power integrity notes
│   ├── mechanics_and_troubleshooting.md  # Kinematics, dual-servo arm & field fixes
│   └── references/                       # Archived original PDF, SVG & C++ reference files
├── assets/
│   └── srijan25_certificate.jpeg         # Srijan '25 Control Craft 3rd Place certificate
├── .gitignore
└── README.md
```

---

## Setup & Flashing Guide

### 1. Install Arduino IDE & ESP32 Board Support
1. Open **Arduino IDE** (`v2.x` recommended).
2. Navigate to **File → Preferences** and add the Espressif ESP32 board manager URL:
   ```text
   https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
   ```
3. Open **Tools → Board → Boards Manager**, search for **`esp32`** by Espressif Systems, and install it.
4. Select **Tools → Board → ESP32 Arduino → DOIT ESP32 DEVKIT V1**.

### 2. Install Required Libraries
Open **Sketch → Include Library → Manage Libraries...** and install:
- **`DabbleESP32`** by STEMpedia
- **`ESP32Servo`** by Kevin Harrington / John K. Bennett *(required on ESP32 instead of AVR `<Servo.h>`)*

### 3. Flash Primary Firmware
1. Open [`firmware/robo_regulate_ble/robo_regulate_ble.ino`](firmware/robo_regulate_ble/robo_regulate_ble.ino).
2. Connect the ESP32 DevKit V1 via USB and select the active **COM / ttyUSB** port.
3. Click **Upload** (if upload stalls on `Connecting...`, hold the **BOOT** button on the ESP32 until flashing starts).

### 4. Pair & Drive via Dabble App
1. Power the robot with the **3S LiPo** battery (verify the L298N `5V` regulator jumper is installed and the ESP32 power LED illuminates).
2. Open the **Dabble** app on your smartphone (Android/iOS), enable Bluetooth, tap the **Connect** icon, and select **`ESP32-BOT`**.
3. Open the **Gamepad** module and switch to digital button mode to drive the 4WD chassis and operate the arm & gripper.

*(Optional Backup Mode)*: Flash [`firmware/alternatives/wifi_webserver_control.ino`](firmware/alternatives/wifi_webserver_control.ino), connect to Wi-Fi **`RoboRegulate-AP`** (password: `roboregulate25`), and browse to **`http://192.168.4.1`**.

---

## Competition Recognition

<p align="center">
  <img src="assets/srijan25_certificate.jpeg" alt="Certificate of Achievement — 3rd Place in Control Craft at Srijan '25, Jadavpur University" width="650">
</p>
