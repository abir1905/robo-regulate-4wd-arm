# Mechanical Architecture & Field Troubleshooting Log

This document details the mechanical design choices, kinematic control strategies, and hardware/software bring-up fixes that enabled **Team Robo Regulate** to secure **3rd Place in Control Craft at Srijan '25** (Jadavpur University, April 2025).

---

## 1. 4WD Skid-Steer (Differential Drive) Kinematics

The chassis uses four 12V DC gear motors (`150–300 RPM`) fitted with high-traction rubber-gripped wheels and driven through L298N H-bridge stages with `ENA`/`ENB` jumpers installed for full-speed torque delivery.

- **Side-Synchronized Pairing:**
  - **Left Rail:** Front-Left (`GPIO 14, 27`) + Back-Left (`GPIO 33, 32`)
  - **Right Rail:** Front-Right (`GPIO 26, 25`) + Back-Right (`GPIO 13, 12`)
- **Zero-Radius Spot Turning:** Because a 4WD skid-steer platform has no steering knuckle, sharp turns around tight *Control Craft* arena obstacles are achieved by counter-rotating the left and right wheel pairs (`turnLeft()` drives the left rail backward `LOW, HIGH` and the right rail forward `HIGH, LOW`; `turnRight()` inverts this).
- **Instant Braking / Coast Stop:** Whenever no D-Pad direction is pressed, `stopMotors()` drives all 8 H-bridge inputs `LOW`, preventing overshoot when lining up the gripper with a target payload.

---

## 2. Dual-Servo Synchronized Arm (`GPIO 4` & `GPIO 5`)

Lifting a payload at the tip of an extended manipulator arm creates a high bending moment ($\tau = r \times F$) at the base pivot. Two design decisions addressed this:

1. **Lightweight Corrugated Cardboard Boom:** Using rigid corrugated cardboard instead of heavy acrylic or metal channels drastically reduces the arm's own deadweight, minimizing static gravitational torque on the base actuators and shifting the center of mass closer to the 4WD wheelbase.
2. **Opposing Dual-Servo Drive:** Two high-torque base servos (`baseServo1` on `GPIO 4` and `baseServo2` on `GPIO 5`) are mounted opposite each other on the same pivot axis and commanded identically (`baseServo1.write(armPos); baseServo2.write(armPos);`).
   - **Doubled Torque Output:** Splits payload lifting effort evenly across two gearboxes.
   - **Symmetric Axial Loading:** Eliminates cantilevered twisting stress on the cardboard boom during lift/lower cycles.
3. **Smooth Incremental Stepping:** Each Dabble `Square` / `Circle` press adjusts `armPos` by `5°` (clamped with `constrain(..., 0, 180)`) on a `20 ms` loop delay. Rather than snapping directly to hard limits, the arm moves smoothly without tipping the chassis or shaking payloads loose.

---

## 3. 3D-Printed Spur-Gear Gripper (`GPIO 18`)

To keep the end-effector compact and lightweight at the tip of the boom, the gripper uses a single actuator (`gripperServo` on `GPIO 18`) driving a 3D-printed spur-gear train:

- **1-to-2 Gear Transmission:** A small central driving pinion gear mounted on the gripper servo shaft meshes with two larger interlocking spur gears attached to the left and right gripper jaws.
- **Self-Centering Symmetric Jaw Motion:** Because the two jaw gears mesh directly with each other, rotating the central pinion forces both jaws to open and close symmetrically at the exact same angular rate—automatically centering target objects in the claw without requiring dual gripper servos or manual alignment.

---

## 4. Hardware Bring-Up & Field Failure Fixes

### Fix 1: Resolving Servo Pinion Gear Slippage Under Load
- **Symptom:** During payload grab tests, the gripper servo rotated internally, but the 3D-printed central pinion gear slipped on the servo output spline when clamping resistance increased, causing asymmetric jaw closure or loss of grip mid-transit.
- **Root Cause:** Smooth or slightly oversized 3D-printed bore tolerances on PLA/PETG gears cannot reliably transmit torque against a small splined servo shaft through press-fit friction alone.
- **Resolution (Mechanical Shaft Locking):**
  - Secured the pinion positively to the servo horn / output shaft using a **servo-horn sandwich** (bolting the printed pinion directly onto a stock cross/disc servo horn mounted with the center retaining screw), reinforced with a tight **friction shim / grub-screw lock** on the spline.
  - This converted torque transfer from friction-only shaft contact into positive mechanical shear through the horn and mounting screws, eliminating slippage under competition loads.

### Fix 2: Correcting Inverted H-Bridge Motor Polarity in Software
- **Symptom:** During initial chassis bring-up, one or more wheels spun backward when commanded forward (causing the robot to crab or spin in place instead of driving straight) due to reversed DC motor lead polarity at the L298N screw terminals.
- **Root Cause:** Tight wiring inside the chassis makes physical terminal swaps error-prone and time-consuming between arena test runs.
- **Resolution (Software Pin-Order / Logic Mapping):**
  - Instead of desoldering or re-routing motor harnesses, inverted channels are corrected directly in firmware by swapping the pin pair definition at the top of the sketch (e.g., swapping `motorFR1 = 26, motorFR2 = 25` to `25, 26`) or adjusting the `(HIGH, LOW)` pair in `setMotor(...)`.
  - Keeping all 8 H-bridge direction pins individually addressable in `setMotor(fl1, fl2, fr1, fr2, bl1, bl2, br1, br2)` allows per-wheel polarity correction in seconds.

### Fix 3: Migrating from AVR `<Servo.h>` & USB Serial Drafts to ESP32 Dabble BLE
- **Symptom:** Early WhatsApp code snippets failed to compile for the ESP32 (`#include <Servo.h>`), and an initial single-character `Serial.read()` test sketch (`'F'`, `'B'`, `'L'`, `'R'`, `'U'`, `'D'`, `'G'`, `'O'`) only accepted commands over the wired USB-UART port.
- **Resolution:**
  - Replaced `<Servo.h>` with `<ESP32Servo.h>` so the ESP32 LEDC hardware timers generate clean 50Hz PWM signals on `GPIO 4`, `GPIO 5`, and `GPIO 18`.
  - Adopted `#include <DabbleESP32.h>` (`Dabble.begin("ESP32-BOT")`) for low-latency wireless Bluetooth gamepad control in competition, while preserving a standalone Soft-AP HTTP web server (`firmware/alternatives/wifi_webserver_control.ino`) as a zero-app browser fallback.
