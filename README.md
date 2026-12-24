# Smart Parking

A model car park that runs itself. Two sensors count the cars, and the gate opens only while one of the three slots is free.

Won **second prize at Project Expo '26**, SRM Institute of Science and Technology (November 2026).

![A 3D model of the car park: a car enters, the next one is refused because it is full, and it gets in after another car leaves](docs/demo.gif)

*A 3D simulation of the model. One car takes the last slot, the next has to wait, and the gate opens for it once a car leaves.*

**[Drive cars into it in your browser](https://ayushmoni.in/#smart-parking)**

![The cardboard model at Project Expo](docs/model.jpg)

*The model at Project Expo '26.*

## What it does

| Event | Response |
|-------|----------|
| Car at the entry, slot free | Gate opens for 4 seconds and the count goes up |
| Car at the entry, all slots taken | Gate stays shut and the buzzer sounds |
| Car at the exit | The count goes down |

The live count is sent to a laptop over USB.

## Build it

You need an Arduino Uno, two HC-SR04 ultrasonic sensors, an SG90 servo, a buzzer and jumper wires.

| Part | Pin | Arduino |
|------|-----|---------|
| Entry HC-SR04 | Trig / Echo | D9 / D10 |
| Exit HC-SR04 | Trig / Echo | D7 / D8 |
| SG90 servo | Signal | D6 |
| Buzzer | + | D5 |
| Sensors and servo | VCC / GND | 5V / GND |
| Buzzer | - | GND |

1. Open `smart_parking/smart_parking.ino` in the Arduino IDE and upload it. It uses the standard Servo library.
2. Open the Serial Monitor at 9600 baud.
3. Hold something within 8 cm of the entry sensor. You should see:

```
READY | parked 0 | free 3
CAR IN | parked 1 | free 2
```

If the gate moves the wrong way, change `GATE_SHUT` and `GATE_OPEN`. If cars are missed or counted too early, change `CAR_CM`.

## How it works

- **The sensors take turns**, so one never hears the other's echo.
- **A reading must repeat** before it counts, which ignores stray echoes.
- **Each car counts once**, when it arrives, however long it waits.
- **The gate waits for the car.** It won't shut while the entry sensor still sees one.
- **Nothing blocks.** The sketch keeps time with `millis()`, so it still sees cars while the gate is open.

## Test it without hardware

The test runs the same sketch on a computer with pretend sensors and a pretend clock:

```bash
g++ -std=c++17 -Itest test/test_parking.cpp -o parking_test && ./parking_test
```

## Limits

- It counts cars in and out. It doesn't know which slot each car is in.
- The count starts at zero when the Arduino restarts, so begin with an empty car park.
- A car that stops and backs out at the entry is still counted.

## About this code

This sketch was rewritten in December 2026 to match how the exhibited model behaved. It isn't the original file from the expo, and it has been tested in simulation, not yet on the model. It was written with AI coding tools.

---

By [Ayush Moni](https://ayushmoni.in), AI & ML student at SRM Institute of Science and Technology.
