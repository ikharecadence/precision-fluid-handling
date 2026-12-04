# Precision Fluid Handling Station (Closed-Loop Embedded Dispensing)
**Controller & Stack:** NodeMCU ESP8266 | Embedded C++ (Arduino) | YF-S201 Hall-Effect Flow Sensor | Optocoupler Relay  
**Domain:** Mechatronics, Embedded Control Systems & Low-Cost Industrial Automation  
**Timeline:** Academic Year 2025–2026 (MIT-WPU, Pune)

---

## Overview
A compact, low-cost **closed-loop automated fluid dispensing station** designed for small-scale perfume and fragrance manufacturing. Instead of open-loop timer estimation, the system uses **hardware interrupt-driven Hall-effect flow sensing (`YF-S201`)** to dynamically track dispensed volume (`0.45 pulses/mL` baseline calibration) and terminate pump actuation at the exact user-specified milliliter target (`10 mL – 9999 mL`).

---

## Technical Report Index 
> (`precision-fluid-handling-station-report.pdf`)

| Sr. No. | Section Contents |
| :---: | :--- |
| **1** | Abstract |
| **2** | Problem Statement |
| **3** | Introduction |
| **4** | System Overview |
| **5** | Design Considerations |
| **6** | Design Calculations |
| **7** | Component Selection & Justification |
| **8** | Overall Justification (Summary) |
| **9** | Circuit Working Explanation |
| **10** | Working Principle |
| **11** | System Operation |
| **12** | Safety Considerations |
| **13** | Simulation & Expected Results |
| **14** | Conclusion |
| **15** | Acknowledgements |
| **16** | Reference |
| **17** | Annexure |

---
## Hardware Pinout & Conflict-Free GPIO Mapping
To interface a `4×4` matrix keypad, `I2C` display, interrupt-driven flow sensor, and active-low relay simultaneously on the **NodeMCU ESP8266** without triggering boot-mode conflicts (`GPIO0`, `GPIO2`, `GPIO15`), the following pin architecture was established:

| Module | Signal / Pin | NodeMCU Pin | GPIO / Channel | Engineering Notes |
| :--- | :--- | :--- | :--- | :--- |
| **5V Optocoupler Relay** | `IN` (Active-LOW) | **D5** | `GPIO14` | `HIGH` at boot keeps pump safely OFF |
| **YF-S201 Flow Sensor** | `Signal` (Yellow) | **D6** | `GPIO12` | `INPUT_PULLUP` with `FALLING` edge ISR |
| **16×2 I2C LCD (`0x27`)** | `SDA` / `SCL` | **D2** / **D1** | `GPIO4` / `GPIO5` | Dedicated I2C bus |
| **4×4 Keypad (Rows)** | `Pin 1–4` (`R1–R4`) | **D0, D7, D3, D4** | `GPIO16, 13, 0, 2` | Driven LOW only post-boot during scan |
| **4×4 Keypad (Cols)** | `Pin 5–8` (`C1–C4`) | **D8, D9, D10, A0** | `GPIO15, RX, TX, ADC0` | `A0` utilized as digital input; Serial off in production |

### Power Distribution Strategy
- **5V Power Rail (`VIN`):** Direct jumper routing from NodeMCU `VIN` to the 5V relay coil, DC pump load, and I2C LCD to eliminate breadboard rail voltage drops that previously caused incomplete relay coil actuation.
- **3.3V Logic Domain:** Common ground (`GND`) shared across all subsystems with optocoupler isolation protecting the ESP8266 from pump motor back-EMF.

---
```text
## HMI & Keypad Control Mapping
Custom logical layout mapped onto a blank `4×4` membrane keypad for rapid batch dispensing:

┌─────────┬─────────┬─────────┬───────────────┐
│    1    │    2    │    3    │  A (250 mL)   │
│    4    │    5    │    6    │  B (500 mL)   │
│    7    │    8    │    9    │  C (1000 mL)  │
│ * (CLR) │    0    │ # (GO)  │   D (RESET)   │
└─────────┴─────────┴─────────┴───────────────┘
```
---

## Key Engineering Takeaways
- **Non-Blocking Interrupt Counting:** Used `ICACHE_RAM_ATTR` ISR routines on `D6` so pulse counting executes in fast RAM without missing pulses during LCD I2C screen refreshes.
- **Power Routing & Signal Integrity:** Resolved relay switching brownouts under USB power by bypassing resistive breadboard power rails for inductive loads.
- **System Scope:** Embedded control logic, closed-loop pulse termination, and HMI workflows were validated on bench hardware; final mechanical nozzle fixture integration was scoped as the next physical build iteration.

---

## Repository Contents
- `precision-fluid-handling-station-layout.md`: Complete ESP8266 C++ firmware with ISR flow counting, keypad state machine, and LCD feedback routines.
- `fluid-handling-station-code.ino`: The code utilised for NodeMCU with the Arduino IDE interface.
- `precision-fluid-handling-station-report.pdf`: Technical documentation covering system architecture, power distribution, safety analysis, and BOM.
