/*
  IoTBhai Full-Stack IoT Engineer Bootcamp
  Chapter 14 · Practical 2 — DC motor with L298N: both directions + speed ramp

  What it does (runs forever, non-blocking):
    FORWARD : ramp 0 -> 255, hold 2 s, ramp 255 -> 0
    STOP    : rest 1 s  (never reverse a spinning motor)
    REVERSE : ramp 0 -> 255, hold 2 s, ramp 255 -> 0
    STOP    : rest 1 s, repeat
  The Serial Monitor (115200) prints direction and duty, so you can see
  the duty where your motor actually starts moving.

  Wiring
    L298N 12V  -> motor supply + (6–12 V battery/adapter)
    L298N GND  -> motor supply -  AND  ESP32 GND   <-- common ground!
    L298N ENA  -> GPIO 25   (remove the ENA jumper first)
    L298N IN1  -> GPIO 27
    L298N IN2  -> GPIO 14
    OUT1/OUT2  -> DC motor
    Do NOT power the ESP32 from the L298N 5V pin while it's on USB.
    Supply above 12 V? Remove the L298N 5V-regulator jumper.

  The L298N drops ~2 V internally: a 6 V supply gives the motor only ~4 V.
  That is one reason the motor just hums at low duty.

  Needs Arduino-ESP32 core 3.x (Boards Manager -> esp32 >= 3.0).
  LEDC API: ledcAttach(pin, freq, bits), ledcWrite(pin, duty)
*/

const int ENA = 25;
const int IN1 = 27;
const int IN2 = 14;

const int PWM_FREQ = 1000;   // 1 kHz suits the slow L298N
const int PWM_BITS = 8;      // duty 0..255

const int  RAMP_STEP     = 5;     // duty change per step
const unsigned long RAMP_EVERY_MS = 40;   // 0->255 takes ~2 s
const unsigned long HOLD_MS  = 2000;
const unsigned long PAUSE_MS = 1000;

enum Phase { RAMP_UP, HOLD, RAMP_DOWN, PAUSE };
Phase phase = RAMP_UP;
bool  forward = true;
int   duty = 0;
unsigned long phaseStart = 0;
unsigned long lastStep   = 0;

void setDirection(bool fwd) {
  digitalWrite(IN1, fwd ? HIGH : LOW);
  digitalWrite(IN2, fwd ? LOW  : HIGH);
}

void stopMotor() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  ledcWrite(ENA, 0);
}

void printState(const char* label) {
  Serial.print(label);
  Serial.print("  dir=");
  Serial.print(forward ? "FORWARD" : "REVERSE");
  Serial.print("  duty=");
  Serial.print(duty);
  Serial.print("/255 (");
  Serial.print(duty * 100 / 255);
  Serial.println("%)");
}

void setup() {
  Serial.begin(115200);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  ledcAttach(ENA, PWM_FREQ, PWM_BITS);
  stopMotor();

  setDirection(forward);
  phaseStart = lastStep = millis();
  Serial.println("Ch14 DC motor ready");
}

void loop() {
  unsigned long now = millis();

  switch (phase) {
    case RAMP_UP:
      if (now - lastStep >= RAMP_EVERY_MS) {
        lastStep = now;
        duty = min(duty + RAMP_STEP, 255);
        ledcWrite(ENA, duty);
        printState("ramp up  ");
        if (duty == 255) { phase = HOLD; phaseStart = now; }
      }
      break;

    case HOLD:
      if (now - phaseStart >= HOLD_MS) { phase = RAMP_DOWN; lastStep = now; }
      break;

    case RAMP_DOWN:
      if (now - lastStep >= RAMP_EVERY_MS) {
        lastStep = now;
        duty = max(duty - RAMP_STEP, 0);
        ledcWrite(ENA, duty);
        printState("ramp down");
        if (duty == 0) {
          stopMotor();
          phase = PAUSE; phaseStart = now;
          Serial.println("-- stopped, resting before direction change --");
        }
      }
      break;

    case PAUSE:
      if (now - phaseStart >= PAUSE_MS) {
        forward = !forward;            // the H-bridge swap
        setDirection(forward);
        phase = RAMP_UP; lastStep = now;
      }
      break;
  }
}
