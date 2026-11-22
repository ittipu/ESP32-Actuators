/*
  IoTBhai Full-Stack IoT Engineer Bootcamp
  Chapter 14 · Practical 1 — Relay: switch a lamp

  What it does
  - Type in the Serial Monitor (115200 baud, "Newline"):
      1  -> lamp ON
      0  -> lamp OFF
      t  -> toggle
      a  -> auto mode: toggles every 2 s (non-blocking, Ch 10 millis() pattern)
  - Any manual command stops auto mode.

  Wiring (1-channel 5 V relay module)
    Relay VCC  -> ESP32 VIN / 5V
    Relay GND  -> ESP32 GND
    Relay IN   -> GPIO 26
    Load side (12 V lamp for the demo — NOT mains on a breadboard):
    12 V +     -> Relay COM
    Relay NO   -> Lamp +
    Lamp -     -> 12 V -
    (Use NC instead of NO if you want the lamp ON when the relay is idle.)

  Note: most cheap relay modules are ACTIVE-LOW (IN = LOW turns the relay ON).
  If yours clicks the wrong way, flip RELAY_ACTIVE_LOW.

  Troubleshooting: relay turns ON but never turns OFF?
  A 5 V active-LOW module driven from a 3.3 V pin may not fully release:
  a HIGH of 3.3 V still leaves ~1.7 V across the module's input LED.
  Fixes: use a 3.3 V-trigger module (or one with a H/L trigger jumper), or,
  on modules with a JD-VCC jumper, feed VCC from 3.3 V and JD-VCC from 5 V.
*/

const int  RELAY_PIN        = 26;
const bool RELAY_ACTIVE_LOW = true;   // true for most blue 1-channel modules

const unsigned long AUTO_INTERVAL_MS = 2000;

bool lampOn   = false;
bool autoMode = false;
unsigned long lastToggle = 0;

void setRelay(bool on) {
  lampOn = on;
  // Translate "on/off" into the pin level this module expects
  bool level = RELAY_ACTIVE_LOW ? !on : on;
  digitalWrite(RELAY_PIN, level ? HIGH : LOW);
  Serial.print("Lamp: ");
  Serial.println(on ? "ON" : "OFF");
}

void setup() {
  Serial.begin(115200);
  pinMode(RELAY_PIN, OUTPUT);
  setRelay(false);               // always start in a known, safe state
  Serial.println("Ch14 Relay ready. Commands: 1 = on, 0 = off, t = toggle, a = auto");
}

void loop() {
  // --- 1. Read commands from Serial ---
  if (Serial.available()) {
    char c = Serial.read();
    switch (c) {
      case '1': autoMode = false; setRelay(true);    break;
      case '0': autoMode = false; setRelay(false);   break;
      case 't': autoMode = false; setRelay(!lampOn); break;
      case 'a':
        autoMode = true;
        lastToggle = millis();
        Serial.println("Auto mode: toggling every 2 s");
        break;
      default: break;            // ignore newline and anything else
    }
  }

  // --- 2. Auto mode, non-blocking ---
  if (autoMode && millis() - lastToggle >= AUTO_INTERVAL_MS) {
    lastToggle = millis();
    setRelay(!lampOn);
  }
}
