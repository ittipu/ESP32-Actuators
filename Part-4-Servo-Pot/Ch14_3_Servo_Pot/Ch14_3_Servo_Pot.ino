/*
  IoTBhai Full-Stack IoT Engineer Bootcamp
  Chapter 14 · Practical 3 — Servo: potentiometer sets the angle

  What it does
  - Reads a potentiometer (raw analogRead 0..4095, Ch 12 style)
  - Maps it to 0..180 degrees and sends it with servo.write()
  - Updates every 20 ms (one servo frame) with millis(), and only moves
    when the angle changes by 2° or more, to stop jitter.
  - Remember: this is OPEN-LOOP. The ESP32 prints the angle it COMMANDED,
    not where the horn really is. Hold the horn and the number won't change.

  Library: "ESP32Servo" by Kevin Harrington (Library Manager), v3.x for core 3.x

  Wiring
    Pot outer pins -> 3.3V and GND, pot middle (wiper) -> GPIO 34 (ADC1, input-only)
    Servo brown/black -> GND (shared with ESP32 GND)
    Servo red         -> separate 5 V supply +   (not the ESP32 3.3V pin)
    Servo orange/yellow (signal) -> GPIO 18
    Tie the 5 V supply GND to the ESP32 GND.
    A 100–470 µF capacitor across the servo 5 V supply soaks up start-up spikes.
*/

#include <ESP32Servo.h>

const int POT_PIN   = 34;
const int SERVO_PIN = 18;

// SG90 pulse range. Nominal is 1000–2000 µs; most SG90s need ~500–2400 µs
// for the full 0–180°. Narrow these if your servo buzzes at the ends.
const int SERVO_MIN_US = 500;
const int SERVO_MAX_US = 2400;

const unsigned long UPDATE_MS = 20;
const int DEADBAND_DEG = 2;
const int SAMPLES = 8;            // simple averaging to calm the ADC

Servo myServo;
int lastAngle = -1;
unsigned long lastUpdate = 0;

int readPotAveraged() {
  long sum = 0;
  for (int i = 0; i < SAMPLES; i++) sum += analogRead(POT_PIN);
  return sum / SAMPLES;
}

void setup() {
  Serial.begin(115200);
  myServo.setPeriodHertz(50);                         // 50 Hz = 20 ms frame
  myServo.attach(SERVO_PIN, SERVO_MIN_US, SERVO_MAX_US);
  Serial.println("Ch14 Servo ready — turn the pot");
}

void loop() {
  if (millis() - lastUpdate < UPDATE_MS) return;
  lastUpdate = millis();

  int raw   = readPotAveraged();                 // 0..4095
  int angle = map(raw, 0, 4095, 0, 180);
  angle = constrain(angle, 0, 180);
  // Snap the ends: the ADC flattens near 0 V / 3.3 V, and the deadband
  // would otherwise leave the servo 1° short of 0 or 180.
  if (angle <= 1)   angle = 0;
  if (angle >= 179) angle = 180;

  if (lastAngle < 0 || abs(angle - lastAngle) >= DEADBAND_DEG) {
    lastAngle = angle;
    myServo.write(angle);

    Serial.print("raw=");
    Serial.print(raw);
    Serial.print("  commanded angle=");
    Serial.print(angle);
    Serial.print("°  pulse≈");
    Serial.print(map(angle, 0, 180, SERVO_MIN_US, SERVO_MAX_US));
    Serial.println(" µs");
  }
}
