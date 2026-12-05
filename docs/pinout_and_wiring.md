# Pinout, Wiring & Power Distribution

This document provides the complete point-to-point wiring reference, controller input mapping, and electrical power/brown-out guidelines for the **Robo Regulate** 4WD Pick-and-Place Robotic Manipulator.

![Hardware Schematic](circuit_diagram.svg)

---

## 1. ESP32 DevKit V1 Pin Mapping

### 4WD H-Bridge Drive Bus (L298N Motor Drivers)

> **Enable Jumpers:** Keep the `ENA` and `ENB` 5V jumpers **installed** on the L298N modules so all four 12V DC gear motors receive full voltage (maximum torque) whenever direction pins are driven.

| Wheel Position | Firmware Symbol | ESP32 GPIO | L298N Input Pin | L298N Output Channel | Forward Logic (`FL/FR/BL/BR`) |
| :--- | :--- | :---: | :---: | :---: | :---: |
| **Front-Left** | `motorFL1` / `motorFL2` | `GPIO 14` / `GPIO 27` | `IN1` / `IN2` | `OUT A` | `HIGH` / `LOW` |
| **Front-Right** | `motorFR1` / `motorFR2` | `GPIO 26` / `GPIO 25` | `IN3` / `IN4` | `OUT B` | `HIGH` / `LOW` |
| **Back-Left** | `motorBL1` / `motorBL2` | `GPIO 33` / `GPIO 32` | `IN1` / `IN2` | `OUT C` | `HIGH` / `LOW` |
| **Back-Right** | `motorBR1` / `motorBR2` | `GPIO 13` / `GPIO 12` | `IN3` / `IN4` | `OUT D` | `HIGH` / `LOW` |

> **Boot-Strapping Note (`GPIO 12`):** On ESP32 DevKit V1 boards, `GPIO 12` (MTDI) is a strapping pin that selects flash voltage (`3.3V` if pulled `LOW`/floating at boot). Because L298N logic inputs are high-impedance and `stopMotors()` initializes all pins `LOW` during `setup()`, the ESP32 boots reliably—avoid adding an external pull-up resistor to `GPIO 12`.

### 50Hz PWM Manipulator Servo Bus (`ESP32Servo.h`)

| Actuator | Firmware Symbol | ESP32 GPIO | Signal Type | Power Rail |
| :--- | :--- | :---: | :---: | :---: |
| **Base Servo 1 (Left)** | `baseServoPin1` | `GPIO 4` | 50Hz PWM | `5V` (7805 Bus) + Common `GND` |
| **Base Servo 2 (Right)** | `baseServoPin2` | `GPIO 5` | 50Hz PWM | `5V` (7805 Bus) + Common `GND` |
| **Gripper Servo** | `gripperServoPin` | `GPIO 18` | 50Hz PWM | `5V` (7805 Bus) + Common `GND` |

---

## 2. Power Distribution & Common Ground Bus

| Source Rail | Destination | Voltage | Notes |
| :--- | :--- | :---: | :--- |
| **3S LiPo Battery (`+`)** | L298N `12V IN` | `11.1V – 12.6V` | Feeds motor H-bridge power stage & onboard 7805 regulator |
| **3S LiPo Battery (`-`)** | L298N `GND` | `0V` | Primary system ground reference |
| **L298N `5V OUT` (7805)** | ESP32 `VIN` | `5.0V` | Enable the 5V regulator jumper on L298N (valid for 12V input) |
| **L298N `5V OUT` (7805)** | 3× Servo `VCC` (Red) | `5.0V` | Parallel 5V bus feeding Base Servo 1, Base Servo 2, and Gripper |
| **L298N `GND`** | ESP32 `GND` + 3× Servo `GND` (Brown/Black) | `0V` | **Mandatory Common Ground** for valid PWM & H-bridge logic levels |

### Power Integrity & Brown-Out Notes
1. **Common Ground Rule:** Never omit the shared ground wire between the L298N `GND`, ESP32 `GND`, and servo `GND` rails. Without a common reference, PWM pulses drift and servos twitch erratically.
2. **ESP32 Brown-Out Risk Under Stall Current:** When both dual-base servos lift a heavy payload simultaneously while all 4 DC motors change direction, transient current draw can cause voltage sag on the 7805 5V rail, triggering the ESP32's internal brown-out detector (`BOD`).
   - Keep the 3S LiPo charged above `11.4V` during competition runs.
   - Use short, thick jumper leads on the `12V` and `5V` power buses, and avoid rapid directional reversals under stalled loads.
   - If upgrading for heavier payloads, offload the 3 servos onto a dedicated external `5V` / `3A–5A` UBEC while keeping `GND` shared with the ESP32.
3. **Why `<ESP32Servo.h>` is Required:** Standard AVR `<Servo.h>` targets Arduino Uno/Nano hardware timers and fails to compile on ESP32. The firmware uses `<ESP32Servo.h>` to allocate ESP32 LEDC hardware PWM channels cleanly at 50Hz.

---

## 3. Dabble Gamepad Controller Mapping (`ESP32-BOT`)

Pair the smartphone **Dabble** app over Bluetooth (`ESP32-BOT`) and open the **Gamepad** module:

| Dabble Input | Subsystem | Action | Firmware Function |
| :--- | :--- | :--- | :--- |
| **D-Pad Up** | 4WD Chassis | Drive Forward | `moveForward()` |
| **D-Pad Down** | 4WD Chassis | Drive Reverse | `moveBackward()` |
| **D-Pad Left** | 4WD Chassis | Zero-Radius Spot Turn Left | `turnLeft()` |
| **D-Pad Right** | 4WD Chassis | Zero-Radius Spot Turn Right | `turnRight()` |
| *(D-Pad Released)* | 4WD Chassis | Immediate All-Wheel Stop | `stopMotors()` |
| **Square** | Dual-Servo Arm | Elevate Arm (`-5°` per cycle, `0°–180°`) | `moveArmUp()` |
| **Circle** | Dual-Servo Arm | Lower Arm (`+5°` per cycle, `0°–180°`) | `moveArmDown()` |
| **Triangle** | Spur-Gear Gripper | Open Jaws (`-5°` per cycle, `0°–180°`) | `gripOpen()` |
| **Cross** | Spur-Gear Gripper | Close Jaws (`+5°` per cycle, `0°–180°`) | `gripClose()` |
