# ESP32 Actuators: Relay, DC Motor and Servo

Arduino code for **Chapter 14: Working with Actuators** of the **IoTBhai Full-Stack IoT Engineer Bootcamp**.

Chapters 11 to 13 were about getting data **in**. Chapter 14 makes the ESP32 **move things**. A GPIO pin can only give about 12 mA at 3.3 V, so every actuator here sits behind a driver: the ESP32 sends a small signal, and the driver switches the real power.

Each part of the chapter is a separate video and a separate folder. Each experiment is standalone: wire it, upload it, and it works.

| Part | Actuator | Experiment | Code |
|---|---|---|---|
| 14.1 | **Intro**: "Sense → Think → Act" | What an actuator is, and why it needs a driver | No code (concepts) |
| 14.2 | **Relay**: "The Magnetic Hand" | Switch a 12 V lamp from the Serial Monitor | [`Part-2-Relay-Lamp`](Part-2-Relay-Lamp) |
| 14.3 | **DC Motor**: "The Two-Way Street" | Speed and direction with an L298N | Coming soon |
| 14.4 | **Servo**: "The Obedient Arm" | Turn a pot, the servo follows | Coming soon |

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

## About

Made for the **IoTBhai Full-Stack IoT Engineer Bootcamp**, Phase 1.
Tested on an ESP32 DevKit with ESP32 Arduino core 3.x, a 5 V 1-channel relay module and a 12 V lamp.

Some "Buy" links in this README are affiliate links. Buying through them supports the channel at no extra cost to you.
More recommended parts: [amazon.com/shop/iotbhai](https://www.amazon.com/shop/iotbhai)

## License

[MIT](LICENSE). Use it, change it and share it in your own projects.
