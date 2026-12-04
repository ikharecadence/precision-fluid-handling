# Layout for the Precision Fluid Handling Station setup:
---

## 🧠 First: What our 8 pins actually are:

The flat ribbon cable has 8 pins in one row. Hold the keypad **face up, buttons toward you, ribbon cable at the top**. Pin 1 is on the **left**, Pin 8 is on the **right**.

> Pins 1 to 4 are the **horizontal rows**. Pins 5 to 8 are the **vertical columns**. 
Every button sits at an intersection. 
When you press a button, it connects one row to one column. 
The NodeMCU figures out *which* button to locate.

```
PIN:   1    2    3    4    5    6    7    8
       ROW1 ROW2 ROW3 ROW4 COL1 COL2 COL3 COL4
```

---

## 🗺️ Button Layout We Are Assigning:

Since the buttons are blank, we assign logical labels that make sense for a fluid filling machine:

```
        COL1    COL2    COL3    COL4
        (Pin5)  (Pin6)  (Pin7)  (Pin8)
ROW1     '1'     '2'     '3'    'A'   ← A = 250ml preset
ROW2     '4'     '5'     '6'    'B'   ← B = 500ml preset  
ROW3     '7'     '8'     '9'    'C'   ← C = 1000ml preset
ROW4     '*'     '0'     '#'    'D'   ← * = clear, # = start, D = reset
```

My small trick: To stick small paper labels on the blank buttons using this map.

---

## 📌 Pin-to-NodeMCU Wiring (Conflict-Free):

| Keypad Pin | Type | NodeMCU Pin | Why This Pin |
|------------|------|-------------|--------------|
| Pin 1 (ROW1) | Output | D0 / GPIO16 | Safe, no boot issues |
| Pin 2 (ROW2) | Output | D7 / GPIO13 | Safe, reliable |
| Pin 3 (ROW3) | Output | D3 / GPIO0 | Read-only row, safe |
| Pin 4 (ROW4) | Output | D4 / GPIO2 | Read-only row, safe |
| Pin 5 (COL1) | Input | D5 / GPIO14 | Safe input |
| Pin 6 (COL2) | Input | D6 / GPIO12 | Safe input |
| Pin 7 (COL3) | Input | D8 / GPIO15 | Safe input |
| Pin 8 (COL4) | Input | D9 / GPIO3 (RX) | Last resort, serial off |

> **D3 and D4 are used as ROW outputs** 
This is safe because rows are only driven LOW *after* boot is complete. 
They are never held LOW during power on.
Not to press any buttons while plugging in USB.

> **This frees up D1, D2 entirely for LCD (SCL, SDA)** and **D5 is now a keypad column** so **move the Relay to D0... wait**, D0 is ROW1. 

---

## 🔄 Full System Pin Map: Everything Together

| Component | Signal | Pin | GPIO |
|-----------|--------|-----|------|
| **Relay** | IN | **D10 / TX** | GPIO1 |
| **Flow Sensor** | Signal | **D2** | GPIO4 |
| **LCD** | SDA | **D2** | GPIO4 |

> 🚨 Flow sensor and LCD **still conflict on D2**:

| Component | Signal | Pin | GPIO |
|-----------|--------|-----|------|
| Relay | IN | **D5** | GPIO14 |
| Flow Sensor | Signal | **D6** | GPIO12 |
| LCD | SDA | **D2** | GPIO4 |
| LCD | SCL | **D1** | GPIO5 |
| Keypad ROW1 | Pin 1 | **D0** | GPIO16 |
| Keypad ROW2 | Pin 2 | **D7** | GPIO13 |
| Keypad ROW3 | Pin 3 | **D3** | GPIO0 |
| Keypad ROW4 | Pin 4 | **D4** | GPIO2 |
| Keypad COL1 | Pin 5 | **D8** | GPIO15 |
| Keypad COL2 | Pin 6 | **D9/RX** | GPIO3 |
| Keypad COL3 | Pin 7 | **D10/TX** | GPIO1 |
| Keypad COL4 | Pin 8 | **A0** | ADC0 |

> 🧒 A0 is normally used for reading voltages (analog). 
But for a keypad column, we only need to know HIGH or LOW, and A0 can do that as a digital input too. 
It works perfectly fine here.

---

## 🏷️ Labels on the Blank Buttons:

Print or hand-write this and stick it on the keypad:

```
┌─────┬─────┬─────┬───────┐
│  1  │  2  │  3  │ 250ml │
│  4  │  5  │  6  │ 500ml │
│  7  │  8  │  9  │  1L   │
│ CLR │  0  │ GO  │  RST  │
└─────┴─────┴─────┴───────┘
```

> `CLR` = clear input · `GO` = start filling · `RST` = full reset

---

## 🪜 Upload Order:

1. Upload I2C scanner first → confirm LCD address
2. Upload this code
3. Test keypad only: type `250` then `#`, confirm LCD shows "Filling 250ml"
4. Calibrate flow sensor with a measuring cup
5. Full system test.