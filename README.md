# 3-Cell Battery Management System (BMS) Prototype

![3-Cell BMS Circuit](3-Cell%20BMS%20Prototype.png)


> **Live Interactive Simulation:** https://www.tinkercad.com/things/kT43ssBma4d-3-cell-bms-prototype
> *(Note: If the link shows "Not Found," Autodesk's standard 1–3 day public gallery review is still pending—all firmware code, schematic files, and circuit diagrams are available directly in this repository).*

An embedded firmware and hardware simulation prototype of a **3-Cell Lithium-Ion Battery Management System (BMS)** built on **Arduino Uno** in **Tinkercad Circuits**. The system monitors individual cell voltages and pack temperature in real time, filters transient sensor noise using a 5-sample sliding median filter, isolates the load using hysteresis-based SPDT relay switching, and logs fault events into a rolling `struct` buffer viewable on a `16x2` I2C LCD.

---

## Key Features

* **Real-Time Multi-Sensor Telemetry:** Continuously samples 3 series-connected cell voltages (`A0–A2`) and pack temperature via a TMP36 analog sensor (`A3`), displaying live readings on a `16x2` I2C LCD (`0x20`).
* **5-Sample Sliding Median Filter:** Rejects simulated transient voltage (`±2.0 V`) and thermal (`±2.0 °C`) spikes using an in-place sorting median filter (`sortThenMedian`) before making protection decisions.
* **Hysteresis Safety & Load Cutoff:** Prevents relay chatter near threshold boundaries using dedicated trip and recovery bands:
  * **Over-Voltage (OV):** Trips at `> 4.20 V`, recovers at `< 4.15 V`
  * **Under-Voltage (UV):** Trips at `< 3.00 V`, recovers at `> 3.05 V`
  * **Over-Temperature (OT):** Trips at `> 45.0 °C`, recovers at `<= 44.0 °C`
  * **Under-Temperature (UT):** Trips at `< 0.0 °C`, recovers at `>= 1.0 °C`
  * **Cell Imbalance Warning (IMB):** Triggers soft alert at `> 0.50 V` cell spread (`max - min`), clears at `< 0.45 V` (keeps load online while alerting the operator).
* **Isolated SPDT Relay Driver Stage:** Uses an NPN BJT transistor (`D4` via `1 kΩ` base resistor) to drive an SPDT relay, disconnecting the load indicator (`Green LED`) during critical faults while triggering visual (`Red LED`) and audible (`400 Hz` piezo buzzer) alarms.
* **Rolling `struct` Fault Logger & Push-Button Recall:** Stores the 5 most recent fault events (`FaultPoint` struct containing combined fault tags, pack voltage, temperature, and timestamp in seconds) in a LIFO rolling array. Holding the `INPUT_PULLUP` push-button (`D7`) cycles through stored faults on the LCD.

---

## Hardware & Pinout Architecture

| Component | Arduino Pin | Role / Notes |
| :--- | :--- | :--- |
| **Potentiometer 1–3** | `A0`, `A1`, `A2` | Simulates individual Li-ion cell voltages (`0–5 V` scaled) |
| **TMP36 Sensor** | `A3` | Analog pack temperature measurement (`(V - 0.5) * 100`) |
| **I2C LCD (`16x2`)** | `A4` (`SDA`), `A5` (`SCL`) | Live voltage/temp telemetry and fault log viewer (`0x20`) |
| **Red Fault LED** | `D2` | Visual indicator (`220 Ω` resistor) for critical faults & imbalance warnings |
| **Piezo Buzzer** | `D3` | Audible `400 Hz` alarm during active warnings or faults |
| **NPN Transistor + SPDT Relay** | `D4` | Low-side driver (`1 kΩ` base resistor) controlling load relay to `Green LED` (`220 Ω` resistor) |
| **Tactile Push-Button** | `D7` (`INPUT_PULLUP`) | Hold-to-view diagnostic recall for the 5-slot fault history |

---

## System Logic Flow

1. **Acquisition (`500 ms` intervals):** Reads raw ADC values from `A0–A3`, injects stochastic noise spikes to stress-test filtering, and updates the live LCD screen.
2. **Filtering (`Every 5 samples / 2.5 s`):** Computes the median of each 5-element buffer (`sortThenMedian`) to obtain clean cell voltages (`cellVoltMed1..3`) and temperature (`clrTemp`).
3. **Evaluation & Actuation:** Evaluates `criticalFault` and `imbalanceWarn` with hysteresis. Trips the relay (`D4 = LOW`) only on critical faults while sounding alarms (`D2`, `D3`) for both warnings and critical faults.
4. **Fault Logging:** Shifts older entries down the `FaultPoint logs` array and writes the newest combined error tag (e.g., `OV IMB`), pack voltage, temperature, and `millis() / 1000` timestamp into `logs`.

---

## Repository Structure

* `bms_prototype.ino` — Complete Arduino C++ firmware for the 3-cell BMS.
* `circuit_preview.png` — Breadboard schematic layout from Tinkercad Circuits.
* `bms_circuit.brd` — Autodesk EAGLE board/netlist layout export.
* `README.md` — System overview, hardware pinout, and logic documentation.

---

## How to Run

1. Open the circuit schematic in **Tinkercad Circuits** (or wire the components on an **Arduino Uno** following the pinout table above).
2. Ensure the `LiquidCrystal_I2C` library is installed (`0x20` I2C address for Tinkercad PCF8574; `0x27` for standard physical modules).
3. Upload `bms_prototype.ino` and click **Start Simulation**.
4. Adjust any potentiometer outside `3.05 V – 4.15 V` or drag the TMP36 above `45 °C` to trigger a fault, then hold the push-button on `D7` to inspect logged fault records on the LCD.
