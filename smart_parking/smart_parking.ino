// Smart Parking
// A model car park for Arduino Uno: two HC-SR04 sensors, one SG90 gate, one buzzer.
//
//   car at the entry, slot free   gate opens for 4 seconds, count goes up
//   car at the entry, car park full   gate stays shut, buzzer sounds
//   car at the exit               count goes down
//
// WIRING
//   Entry HC-SR04   Trig D9   Echo D10
//   Exit HC-SR04    Trig D7   Echo D8
//   SG90 gate       Signal D6
//   Buzzer          + D5   - GND
//   All VCC to 5V, all GND to GND
//
// Open the Serial Monitor at 9600 baud to see the live count.

#include <Servo.h>

const byte ENTRY_TRIG = 9, ENTRY_ECHO = 10;
const byte EXIT_TRIG = 7, EXIT_ECHO = 8;
const byte GATE_PIN = 6, BUZZER_PIN = 5;

const int SLOTS = 3;
const int CAR_CM = 8;                    // nearer than this = a car is there
const int GATE_SHUT = 0, GATE_OPEN = 90; // servo angles, adjust to your barrier
const unsigned long OPEN_MS = 4000;      // how long the gate stays open
const unsigned long PING_MS = 60;        // gap between pings so echoes don't mix
const int CONFIRM = 2;                   // readings in a row before a change counts

struct Eye {
  byte trig, echo;
  bool car;       // is a car there now?
  int streak;     // readings in a row that disagree with `car`
};

Eye entry = {ENTRY_TRIG, ENTRY_ECHO, false, 0};
Eye leaving = {EXIT_TRIG, EXIT_ECHO, false, 0};

Servo gate;
int parked = 0;                          // set this if cars are already inside
bool gateOpen = false;
unsigned long openedAt = 0, lastPing = 0;
bool entryTurn = true;                   // the two sensors take turns

// Distance in cm, or 999 when nothing answers.
int readCm(const Eye &e) {
  digitalWrite(e.trig, LOW);
  delayMicroseconds(2);
  digitalWrite(e.trig, HIGH);
  delayMicroseconds(10);
  digitalWrite(e.trig, LOW);
  unsigned long us = pulseIn(e.echo, HIGH, 6000UL);   // about 1 m, plenty for a model
  return us == 0 ? 999 : (int)(us / 58);
}

// Updates one sensor. Returns true once, at the moment a car arrives.
bool carArrived(Eye &e) {
  bool now = readCm(e) < CAR_CM;
  if (now == e.car) {
    e.streak = 0;
    return false;
  }
  if (++e.streak < CONFIRM) return false;
  e.streak = 0;
  e.car = now;
  return now;
}

void report(const __FlashStringHelper *what) {
  Serial.print(what);
  Serial.print(F(" | parked "));
  Serial.print(parked);
  Serial.print(F(" | free "));
  Serial.println(SLOTS - parked);
}

void carAtEntry() {
  if (parked >= SLOTS) {
    tone(BUZZER_PIN, 1000, 600);
    report(F("FULL"));
    return;
  }
  parked++;
  gate.write(GATE_OPEN);
  gateOpen = true;
  openedAt = millis();
  report(F("CAR IN"));
}

void carAtExit() {
  if (parked > 0) parked--;
  report(F("CAR OUT"));
}

void setup() {
  pinMode(ENTRY_TRIG, OUTPUT);
  pinMode(ENTRY_ECHO, INPUT);
  pinMode(EXIT_TRIG, OUTPUT);
  pinMode(EXIT_ECHO, INPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  gate.attach(GATE_PIN);
  gate.write(GATE_SHUT);
  Serial.begin(9600);
  report(F("READY"));
}

void loop() {
  unsigned long now = millis();

  // Never shut the gate on a car that is still under it.
  if (gateOpen && now - openedAt >= OPEN_MS && !entry.car) {
    gate.write(GATE_SHUT);
    gateOpen = false;
  }

  if (now - lastPing < PING_MS) return;
  lastPing = now;
  if (entryTurn) {
    if (carArrived(entry)) carAtEntry();
  } else {
    if (carArrived(leaving)) carAtExit();
  }
  entryTurn = !entryTurn;
}
