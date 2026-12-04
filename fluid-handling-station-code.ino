// ============================================================
//   PRECISION FLUID FILLING SYSTEM
//   NodeMCU ESP8266 | Blank 4x4 Keypad | YF-S201 | Relay | I2C LCD
// ============================================================

#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Keypad.h>

// ============================================================
// PIN DEFINITIONS
// ============================================================

---
// SYSTEM RELAY FUNCTION
#define RELAY D5

void setup() {
  pinMode(RELAY, OUTPUT);

  // Ensure OFF at boot
  digitalWrite(RELAY, HIGH);

  delay(2000); // settle time

  // ON
  digitalWrite(RELAY, LOW);
  delay(5000);

  // OFF forever
  digitalWrite(RELAY, HIGH);
}

void loop() {
  // nothing forever ♾️
}

////

#include <Keypad.h>

#define RELAY D5

// Keypad setup
const byte ROWS = 4;
const byte COLS = 4;

char keys[ROWS][COLS] = {
  {'1','2','3','A'},
  {'4','5','6','B'},
  {'7','8','9','C'},
  {'*','0','#','D'}
};

// Row pins
byte rowPins[ROWS] = {D0, D7, D3, D4};

// Column pins
byte colPins[COLS] = {D8, 3, 1, A0}; // RX=3, TX=1

Keypad keypad = Keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS);

bool triggered = false;

void setup() {
  pinMode(RELAY, OUTPUT);

  // Relay OFF initially
  digitalWrite(RELAY, HIGH);
}

void loop() {

  if (!triggered) {
    char key = keypad.getKey();

    if (key) {
      triggered = true;

      // Turn pump ON
      digitalWrite(RELAY, LOW);
      delay(3000);

      // Turn pump OFF forever
      digitalWrite(RELAY, HIGH);
    }
  }

  // Do nothing forever after trigger
}
---

#define RELAY_PIN   D5    // Relay IN  → LOW = pump ON
#define FLOW_PIN    D6    // YF-S201 signal wire

// ============================================================
// LCD  (try 0x3F if screen stays blank)
// ============================================================
LiquidCrystal_I2C lcd(0x27, 16, 2);

// ============================================================
// KEYPAD, 4x4, blank buttons, labels assigned below
// ============================================================
const byte ROWS = 4;
const byte COLS = 4;

//  Button layout we are assigning to blank keys:
//  ┌─────┬─────┬─────┬──────┐
//  │  1  │  2  │  3  │  A   │  ← ROW1  (A = 250ml preset)
//  │  4  │  5  │  6  │  B   │  ← ROW2  (B = 500ml preset)
//  │  7  │  8  │  9  │  C   │  ← ROW3  (C = 1000ml preset)
//  │  *  │  0  │  #  │  D   │  ← ROW4  (* = clear, # = start, D = reset)
//  └─────┴─────┴─────┴──────┘
char keys[ROWS][COLS] = {
  {'1','2','3','A'},
  {'4','5','6','B'},
  {'7','8','9','C'},
  {'*','0','#','D'}
};

// Pin1=ROW1, Pin2=ROW2, Pin3=ROW3, Pin4=ROW4
byte rowPins[ROWS] = {D0, D7, D3, D4};

// Pin5=COL1, Pin6=COL2, Pin7=COL3, Pin8=COL4
byte colPins[COLS] = {D8, D9, D10, A0};

Keypad keypad = Keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS);

// ============================================================
// FLOW SENSOR CALIBRATION
// YF-S201 spec: ~450 pulses per litre = 0.45 pulses per ml
// Tune this after real-world calibration test
// ============================================================
float PULSES_PER_ML = 0.45;

// ============================================================
// SYSTEM STATE
// ============================================================
volatile long pulseCount = 0;
long   targetPulses      = 0;
int    targetML          = 0;
String inputBuffer       = "";
bool   filling           = false;
bool   fillingDone       = false;

// ============================================================
// FLOW SENSOR INTERRUPT, fires on every pulse
// ICACHE_RAM_ATTR keeps it in fast RAM on ESP8266
// ============================================================
ICACHE_RAM_ATTR void flowPulse() {
  pulseCount++;
}

// ============================================================
// SETUP
// ============================================================
void setup() {
  Serial.begin(115200);
  delay(100);

  // Relay, start with pump OFF
  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, HIGH);   // HIGH = OFF for active-LOW relay

  // Flow sensor
  pinMode(FLOW_PIN, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(FLOW_PIN), flowPulse, FALLING);

  // LCD
  Wire.begin(D2, D1);   // SDA = D2, SCL = D1
  lcd.init();
  lcd.backlight();

  // Boot screen
  lcd.setCursor(0, 0);
  lcd.print(" FLUID  FILLER ");
  lcd.setCursor(0, 1);
  lcd.print("  System Ready  ");
  delay(2000);

  showInputScreen();
}

// ============================================================
// MAIN LOOP
// ============================================================
void loop() {

  // FILLING IN PROGRESS ──────────────────────────────────
  if (filling) {
    long snapshotPulses = pulseCount;
    int  mlDone         = (int)(snapshotPulses / PULSES_PER_ML);

    // Live display update
    lcd.setCursor(0, 1);
    lcd.print("Got:");
    lcd.print(mlDone);
    lcd.print("ml/");
    lcd.print(targetML);
    lcd.print("ml    ");   // trailing spaces wipe old digits

    // Target reached?
    if (snapshotPulses >= targetPulses) {
      stopPump();
      fillingDone = true;
      filling     = false;
      showDoneScreen(mlDone);
    }
    return;
  }

  // FILLING COMPLETE, wait for keypress to reset ────────
  if (fillingDone) {
    if (keypad.getKey()) {
      fillingDone  = false;
      inputBuffer  = "";
      targetML     = 0;
      showInputScreen();
    }
    return;
  }

  // WAITING FOR INPUT ────────────────────────────────────
  char key = keypad.getKey();
  if (!key) return;

  // --- CLEAR ---
  if (key == '*') {
    inputBuffer = "";
    showInputScreen();
    return;
  }

  // --- RESET / CANCEL ---
  if (key == 'D') {
    inputBuffer = "";
    targetML    = 0;
    showInputScreen();
    return;
  }

  // --- PRESETS ---
  if (key == 'A') { inputBuffer = "250";  updateInputDisplay(); return; }
  if (key == 'B') { inputBuffer = "500";  updateInputDisplay(); return; }
  if (key == 'C') { inputBuffer = "1000"; updateInputDisplay(); return; }

  // --- START FILLING ---
  if (key == '#') {
    if (inputBuffer.length() == 0) {
      lcd.setCursor(0, 1);
      lcd.print("Enter ml first! ");
      delay(1000);
      showInputScreen();
      return;
    }

    targetML = inputBuffer.toInt();

    if (targetML < 10 || targetML > 9999) {
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("Range: 10-9999");
      lcd.setCursor(0, 1);
      lcd.print("ml only. Retry. ");
      delay(2000);
      inputBuffer = "";
      showInputScreen();
      return;
    }

    startFilling();
    return;
  }

  // --- NUMERIC DIGIT (max 4 digits) ---
  if (isDigit(key) && inputBuffer.length() < 4) {
    inputBuffer += key;
    updateInputDisplay();
  }
}

// ============================================================
// START FILLING
// ============================================================
void startFilling() {
  pulseCount   = 0;
  targetPulses = (long)(targetML * PULSES_PER_ML);
  filling      = true;

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Filling ");
  lcd.print(targetML);
  lcd.print("ml...");
  lcd.setCursor(0, 1);
  lcd.print("Got:0ml/");
  lcd.print(targetML);
  lcd.print("ml    ");

  digitalWrite(RELAY_PIN, LOW);   // LOW = relay ON = pump ON

  Serial.print("[START] Target: ");
  Serial.print(targetML);
  Serial.println(" ml");
}

// ============================================================
// STOP PUMP
// ============================================================
void stopPump() {
  digitalWrite(RELAY_PIN, HIGH);   // HIGH = relay OFF = pump OFF
  Serial.println("[STOP] Pump off.");
}

// ============================================================
// SCREEN: INPUT PROMPT
// ============================================================
void showInputScreen() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Enter ml, # fill");
  lcd.setCursor(0, 1);
  lcd.print("> ");
}

// ============================================================
// SCREEN: LIVE DIGIT UPDATE
// ============================================================
void updateInputDisplay() {
  lcd.setCursor(0, 1);
  lcd.print("> ");
  lcd.print(inputBuffer);
  lcd.print(" ml     ");
}

// ============================================================
// SCREEN: FILL COMPLETE
// ============================================================
void showDoneScreen(int mlDispensed) {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Done! ");
  lcd.print(mlDispensed);
  lcd.print(" ml OK");
  lcd.setCursor(0, 1);
  lcd.print("Any key to reset");

  Serial.print("[DONE] Dispensed: ");
  Serial.print(mlDispensed);
  Serial.println(" ml");
}
END of CODE
