# ESP32 Actuators: Relay, DC Motor and Servo

Arduino code for **Chapter 14: Working with Actuators** of the **IoTBhai Full-Stack IoT Engineer Bootcamp**.

Chapters 11 to 13 were about getting data **in**. Chapter 14 makes the ESP32 **move things**. A GPIO pin can only give about 12 mA at 3.3 V, so every actuator here sits behind a driver: the ESP32 sends a small signal, and the driver switches the real power.

Each part of the chapter is a separate video and a separate folder. Each experiment is standalone: wire it, upload it, and it works.

| Part | Actuator | Experiment | Code |
|---|---|---|---|
| 14.1 | **Intro**: "Sense → Think → Act" | What an actuator is, and why it needs a driver | No code (concepts) |
| 14.2 | **Relay**: "The Magnetic Hand" | Switch a 12 V lamp from the Serial Monitor | [`Part-2-Relay-Lamp`](Part-2-Relay-Lamp) |
| 14.3 | **DC Motor**: "The Two-Way Street" | Speed and direction with an L298N | [`Part-3-DC-Motor-L298N`](Part-3-DC-Motor-L298N) |
| 14.4 | **Servo**: "The Obedient Arm" | Turn a pot, the servo follows | [`Part-4-Servo-Pot`](Part-4-Servo-Pot) |

---

## Part 14.2: ESP32 Relay Module with a 12 V Lamp

A relay is a switch moved by a magnet. A small current through its coil pulls a metal arm, and the arm closes a separate set of contacts. The ESP32 side and the lamp side are **two circuits that never touch**, so a 3.3 V pin can switch a 12 V lamp.

### What you need

| Part | Notes |
|---|---|
| ESP32 DevKit | Any ESP32 dev board with GPIO26 and a VIN (5V) pin. Buy: [AliExpress](https://s.click.aliexpress.com/e/_c2IAMVUX) · [Amazon](https://amzn.to/493Wv5A) |
| 5 V 1-channel relay module | The common blue module (SRD-05VDC-SL-C relay, 3 screw terminals). Most are **active-LOW** |
| 12 V lamp | A small 12 V bulb or LED lamp |
| 12 V power adapter | Powers the lamp only |
| Jumper wires | Female-to-female, plus wire for the screw terminals |
| USB data cable | A charge-only cable won't upload |

### Wiring

**Control side (ESP32 → relay module):**

| Relay module pin | ESP32 pin |
|---|---|
| VCC | VIN (5V from USB) |
| GND | GND |
| IN | GPIO26 |

**Load side (12 V supply → lamp):**

| From | To |
|---|---|
| 12 V + | Relay **COM** |
| Relay **NO** | Lamp + |
| Lamp − | 12 V − |

Use **NO** (normally open) so the lamp is OFF when the relay is idle. Use **NC** instead if you want the lamp ON when the relay is idle.

> ⚠️ **Do not switch mains (230 V / 120 V) on a breadboard.** This experiment uses 12 V on purpose. Mains needs an enclosure, proper wire, a fuse and someone qualified to check it.

### Software

1. **Arduino IDE** with the **ESP32 board package** (core 3.x) installed.
2. Board: **ESP32 Dev Module**.
3. Libraries: none. The sketch only uses `digitalWrite()`.
4. Serial Monitor: **115200 baud**, line ending **Newline**.

### The sketch

#### [`Ch14_1_Relay_Lamp`](Part-2-Relay-Lamp/Ch14_1_Relay_Lamp/Ch14_1_Relay_Lamp.ino): switch the lamp from the Serial Monitor

Type a command in the Serial Monitor:

| Command | What happens |
|---|---|
| `1` | Lamp ON |
| `0` | Lamp OFF |
| `t` | Toggle |
| `a` | Auto mode: toggles every 2 s, without `delay()` (the `millis()` pattern from Chapter 10) |

Any manual command stops auto mode.

Expected Serial Monitor output:

```
Lamp: OFF
Ch14 Relay ready. Commands: 1 = on, 0 = off, t = toggle, a = auto
Lamp: ON
Lamp: OFF
Auto mode: toggling every 2 s
Lamp: ON
Lamp: OFF
```

All the pin logic lives in one function. The rest of the sketch just says "on" or "off":

```cpp
const bool RELAY_ACTIVE_LOW = true;   // true for most blue 1-channel modules

void setRelay(bool on) {
  lampOn = on;
  bool level = RELAY_ACTIVE_LOW ? !on : on;
  digitalWrite(RELAY_PIN, level ? HIGH : LOW);
}
```

### Troubleshooting

| Problem | Likely cause | Fix |
|---|---|---|
| Lamp is ON when the code says OFF | `RELAY_ACTIVE_LOW` doesn't match your module | Flip it to `false` (active-HIGH module) |
| Relay never clicks, module LED stays off | Module GND not connected to ESP32 GND | Tie the grounds together. The signal needs a return path |
| Relay chatters, clicks weakly, or the ESP32 resets | Module VCC on the 3V3 pin | Power the module from **VIN** (5V). The coil needs about 70 mA at 5 V |
| Lamp is ON at boot and goes OFF on `1` | Lamp wired to **NC** | Move the wire to **NO** |
| Relay turns ON but never turns OFF | A 3.3 V HIGH can't fully release a 5 V active-LOW module | Use a 3.3 V-trigger module, or one with an H/L jumper. On modules with a JD-VCC jumper: VCC from 3V3, JD-VCC from 5V |
| Garbage in the Serial Monitor | Wrong baud rate | Set 115200 |
| Upload fails | Charge-only USB cable | Use a data cable |

### Key ideas

- **Two circuits that never touch.** The coil side talks to the ESP32. The contact side carries the load. A small signal switches a big load.
- **COM, NO and NC.** "Normally" means when the coil is **off**. NO is open at rest, NC is closed at rest. Pick the one that is safe if the ESP32 loses power.
- **Flyback.** A coil fights being switched off and throws a voltage spike. The diode on the module catches it. A bare relay needs its own diode.
- **Active-LOW.** On most modules, `LOW` turns the relay **ON**. Hide that in one function (`setRelay`) so the rest of the code reads naturally.
- **Common ground.** The ESP32 and the module share GND. The 12 V lamp circuit stays separate.
- **Start safe.** `setRelay(false)` in `setup()` puts the lamp in a known state on every boot.

---

## Part 14.3: ESP32 DC Motor with an L298N Motor Driver

A DC motor has two rules. **Voltage sets the speed, polarity sets the direction.** Swap the battery wires and it spins the other way. An H-bridge does that swap with four switches, so the ESP32 can reverse the motor without touching a wire, like a two-way street for current. The L298N has two H-bridges, and this experiment uses one.

### What you need

| Part | Notes |
|---|---|
| ESP32 DevKit | Any ESP32 dev board with GPIO25, 27 and 14. Buy: [AliExpress](https://s.click.aliexpress.com/e/_c2IAMVUX) · [Amazon](https://amzn.to/493Wv5A) |
| L298N motor driver module | The red board with the black heatsink |
| DC motor, 6–12 V | A TT gear motor or any small brushed DC motor |
| 6–12 V supply | A battery pack or adapter, **for the motor only** |
| Jumper wires | Female-to-female, plus wire for the screw terminals |
| USB data cable | A charge-only cable won't upload |

### Wiring

**Remove the ENA jumper first.** With it on, ENA is tied to 5 V and the motor always runs at full speed.

| L298N pin | Connect to |
|---|---|
| ENA | GPIO25 (PWM, speed) |
| IN1 | GPIO27 (direction) |
| IN2 | GPIO14 (direction) |
| OUT1 / OUT2 | The two motor wires |
| 12V | Motor supply + |
| GND | Motor supply − **and** ESP32 GND (common ground) |

> **Don't power the motor from the ESP32.** The 5V / VIN pin can't supply a motor's start-up current, and the ESP32 will reset. Don't power the ESP32 from the L298N's 5V pin while it's also on USB.
>
> **Supply above 12 V?** Remove the L298N's 5V-regulator jumper.

### Software

1. **Arduino IDE** with the **ESP32 board package**, core **3.x** (Boards Manager → esp32 ≥ 3.0). The sketch uses the 3.x LEDC API: `ledcAttach()` and `ledcWrite()`.
2. Board: **ESP32 Dev Module**.
3. Libraries: none.
4. Serial Monitor: **115200 baud**.

### How the L298N is driven

| ENA | IN1 | IN2 | Motor |
|---|---|---|---|
| PWM | HIGH | LOW | Forward, speed = duty |
| PWM | LOW | HIGH | Reverse, speed = duty |
| HIGH | Same as IN2 | Same as IN1 | **Brake**: both motor terminals shorted together, fast stop |
| LOW | Any | Any | **Coast**: power off, the motor spins down on its own |

PWM switches ENA on and off 1000 times a second. The duty (0–255) sets how much of each cycle the motor gets power, so it sets the speed.

### The sketch

#### [`Ch14_2_DC_Motor_L298N`](Part-3-DC-Motor-L298N/Ch14_2_DC_Motor_L298N/Ch14_2_DC_Motor_L298N.ino): both directions with a speed ramp

A four-state machine runs forever, with no `delay()`:

| State | What happens |
|---|---|
| `RAMP_UP` | Duty 0 → 255 in steps of 5 every 40 ms (about 2 s) |
| `HOLD` | Full speed for 2 s |
| `RAMP_DOWN` | Duty 255 → 0, then stop |
| `PAUSE` | Rest 1 s, then flip direction and start again |

The pause matters: **never reverse a spinning motor.** That slams it and causes a big current spike.

Expected Serial Monitor output:

```
Ch14 DC motor ready
ramp up    dir=FORWARD  duty=5/255 (1%)
ramp up    dir=FORWARD  duty=10/255 (3%)
...
ramp up    dir=FORWARD  duty=255/255 (100%)
ramp down  dir=FORWARD  duty=250/255 (98%)
...
ramp down  dir=FORWARD  duty=0/255 (0%)
-- stopped, resting before direction change --
ramp up    dir=REVERSE  duty=5/255 (1%)
```

Watch the duty value: the motor doesn't start at 1%. Note the duty where yours actually starts turning.

### Troubleshooting

| Problem | Likely cause | Fix |
|---|---|---|
| Motor runs at full speed, no ramp | ENA jumper still on | Remove the jumper and wire ENA to GPIO25 |
| Motor doesn't move, or twitches randomly | No common ground | Tie the motor supply GND to ESP32 GND |
| ESP32 resets when the motor starts | Motor powered from the ESP32's 5V / VIN | Give the L298N its own 6–12 V supply |
| Motor jerks and the ESP32 resets on direction change | Reversing at full speed | Ramp down, stop, pause, then reverse (the sketch does this) |
| Motor only hums at low duty | Not enough voltage: low duty plus the L298N's ~2 V drop | Use a higher supply, or start the ramp from the duty where it moves |
| Motor turns the wrong way | Motor wires swapped | Swap OUT1 and OUT2, or swap the IN1/IN2 logic |
| `'ledcAttach' was not declared` | Old ESP32 core 2.x | Update the ESP32 board package to 3.x |
| Upload fails | Charge-only USB cable | Use a data cable |

### Key ideas

- **Voltage → speed, polarity → direction.** The H-bridge controls polarity, PWM on ENA controls the average voltage.
- **Shoot-through.** If both switches on one side of an H-bridge close together, the supply is shorted. The L298N's IN1/IN2 logic prevents it.
- **Coast vs brake.** ENA LOW lets the motor spin down on its own. IN1 = IN2 with ENA HIGH shorts the motor and stops it fast.
- **The L298N drops about 2 V.** A 6 V supply gives the motor only about 4 V. That's one reason a motor hums instead of turning.
- **Separate power, common ground.** The motor gets its own supply. The ESP32 only sends signals, and all grounds are tied together.
- **No `delay()`.** The state machine uses `millis()` (Chapter 10), so the loop stays free for sensors and commands.

---

## Part 14.4: ESP32 Servo (SG90) with a Potentiometer

A servo is a motor that checks its own work. Inside it are a small DC motor, gears, a potentiometer on the output shaft and a control chip. You send it an angle as a pulse width, and it turns until its own pot agrees. Turn the knob on your pot, and the arm follows.

### What you need

| Part | Notes |
|---|---|
| ESP32 DevKit | Any ESP32 dev board with GPIO18 and GPIO34. Buy: [AliExpress](https://s.click.aliexpress.com/e/_c2IAMVUX) · [Amazon](https://amzn.to/493Wv5A) |
| SG90 micro servo | Or an MG90S (metal gears). Three wires: brown, red, orange |
| Potentiometer, 5–10 kΩ | Any linear pot. The ESP32 reads the ratio, so the exact value doesn't matter |
| 5 V supply | For the servo only: a 5 V adapter, USB power bank breakout or 4×AA |
| 100–470 µF capacitor | Across the servo's 5 V supply, to soak up start-up spikes |
| Jumper wires + breadboard | |
| USB data cable | A charge-only cable won't upload |

### Wiring

| From | To |
|---|---|
| Pot outer pin 1 | 3V3 |
| Pot outer pin 2 | GND |
| Pot middle pin (wiper) | GPIO34 |
| Servo orange / yellow (signal) | GPIO18 |
| Servo red (+) | **Separate 5 V supply +** |
| Servo brown / black (GND) | 5 V supply − **and** ESP32 GND |
| Capacitor | Across the 5 V supply (+ to +, − to −) |

> **Don't power the servo from the 3V3 pin.** A moving servo can pull several hundred mA and will reset the ESP32. Give it its own 5 V and tie the grounds together.
>
> **Why GPIO34?** It's on **ADC1**. ADC2 pins stop working as soon as Wi-Fi is on, so keep analog inputs on GPIO32–39. GPIO34 is input-only, which is fine for a pot.
>
> Servo turns the wrong way? Swap the pot's two outer pins.

### Software

1. **Arduino IDE** with the **ESP32 board package** (core 3.x) installed.
2. Board: **ESP32 Dev Module**.
3. Library: install **ESP32Servo** by *Kevin Harrington*, **v3.x**, from the Library Manager. (The standard Arduino `Servo` library doesn't work on the ESP32.)
4. Serial Monitor: **115200 baud**.

### How the angle is sent

The ESP32 sends one pulse every 20 ms (**50 Hz**). The pulse width is the angle:

| Pulse width | Angle |
|---|---|
| 500 µs | 0° |
| 1450 µs | 90° |
| 2400 µs | 180° |

The nominal servo range is 1000–2000 µs, but most SG90s need about 500–2400 µs for the full 0–180°. The sketch passes this range to `attach()`.

### The sketch

#### [`Ch14_3_Servo_Pot`](Part-4-Servo-Pot/Ch14_3_Servo_Pot/Ch14_3_Servo_Pot.ino): the pot sets the angle

Every 20 ms (one servo frame, with `millis()`, no `delay()`), the sketch does five things:

1. **Read** the pot with `analogRead()` (0–4095).
2. **Average** 8 readings to calm the ADC noise.
3. **Map** 0–4095 to 0–180°, and snap the last degree at each end to 0 and 180.
4. **Filter**: only move if the angle changed by 2° or more (the deadband). This stops the jitter.
5. **Write** the angle with `myServo.write()`.

Expected Serial Monitor output as you turn the pot:

```
Ch14 Servo ready — turn the pot
raw=0  commanded angle=0°  pulse≈500 µs
raw=1024  commanded angle=45°  pulse≈975 µs
raw=2048  commanded angle=90°  pulse≈1450 µs
raw=4095  commanded angle=180°  pulse≈2400 µs
```

It prints the **commanded** angle, not the real one. Hold the horn so it can't move, and the number doesn't change. The servo knows where it is; the ESP32 never does.

### Troubleshooting

| Problem | Likely cause | Fix |
|---|---|---|
| ESP32 resets when the servo moves | Servo red on the 3V3 pin | Power the servo from a separate 5 V supply |
| Servo twitches randomly or doesn't move | Servo GND not tied to ESP32 GND | Connect the 5 V supply GND to ESP32 GND |
| Servo jitters even when the pot is still | Raw `analogRead()` sent straight to `write()` | Keep the averaging and the 2° deadband |
| Servo buzzes or strains at 0° or 180° | Pulse range wider than your servo's end stops | Narrow `SERVO_MIN_US` / `SERVO_MAX_US` (try 600 / 2300) |
| Pot reads 4095 or garbage once Wi-Fi is on | Pot on an ADC2 pin | Move it to an ADC1 pin (GPIO32–39) |
| Servo turns the opposite way to the knob | Pot outer pins swapped | Swap the 3V3 and GND wires on the pot |
| `ESP32Servo.h: No such file` | Library not installed | Install ESP32Servo v3.x from the Library Manager |
| Upload fails | Charge-only USB cable | Use a data cable |

### Key ideas

- **Closed loop inside, open loop outside.** The servo compares its own pot with your pulse and corrects itself. The ESP32 gets no feedback at all.
- **The angle is a pulse width,** repeated at 50 Hz. Not the duty cycle, not the voltage.
- **End stops.** The gears can't go past about 0° and 180°. `write()` clamps angles to 0–180, so `write(200)` just gives 180. A pulse range that's too wide still pushes the gears into the stop.
- **Filter noisy inputs.** Averaging smooths the ADC. A deadband stops tiny changes from moving the arm.
- **ADC1 only with Wi-Fi.** Use GPIO32–39 for analog inputs in any project that will go online.
- **Separate power, common ground.** Same rule as the relay and the DC motor.

---

## Chapter 14 complete

| | Relay | DC Motor + L298N | Servo |
|---|---|---|---|
| **Metaphor** | The Magnetic Hand | The Two-Way Street | The Obedient Arm |
| **Question it answers** | Is it on? | How fast, which way? | At what angle? |
| **Signal** | Digital HIGH / LOW | PWM on ENA + 2 direction pins | 50 Hz pulse, 500–2400 µs |
| **Driver** | Relay module | L298N H-bridge | Built into the servo |
| **Code** | `digitalWrite()` | `ledcWrite()` + `digitalWrite()` | `myServo.write()` (ESP32Servo) |
| **Power** | Isolated contacts, own supply | Own 6–12 V supply | Own 5 V supply |
| **Feedback** | None | None | Inside the servo only. The ESP32 gets none |

**The pattern:** a small signal decides, a separate supply does the work, and all grounds meet.

### Chapter lab: night lamp + pointer

Combine Part 14.2 and Part 14.4 on one ESP32. The LDR from Chapter 12 switches the relay lamp when it gets dark, and the pot still sets the servo. Both run at the same time.

1. Relay on GPIO26, servo on GPIO18, pot on GPIO34, LDR on another ADC1 pin (GPIO32–39).
2. One `loop()`, no `delay()`: a `millis()` timer for each job (Chapter 10).
3. Add hysteresis to the lamp: on below one light level, off above a higher one, so it doesn't chatter at dusk.
4. Separate 5 V for the servo, 12 V for the lamp, every GND tied together.

Next: **Chapter 15, Power Management & Deep Sleep.** Everything so far ran on USB. Next, these builds become battery nodes that last for months.

---

## About

Made for the **IoTBhai Full-Stack IoT Engineer Bootcamp**, Phase 1.
Tested on an ESP32 DevKit with ESP32 Arduino core 3.x, a 5 V 1-channel relay module with a 12 V lamp, an L298N motor driver with a DC motor, and an SG90 servo with a 5 kΩ potentiometer.

Some "Buy" links in this README are affiliate links. Buying through them supports the channel at no extra cost to you.
More recommended parts: [amazon.com/shop/iotbhai](https://www.amazon.com/shop/iotbhai)

## License

[MIT](LICENSE). Use it, change it and share it in your own projects.
