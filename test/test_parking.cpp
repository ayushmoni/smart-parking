// Runs the real sketch on a computer with pretend sensors and a pretend clock.
//   g++ -std=c++17 -Itest test/test_parking.cpp -o parking_test && ./parking_test
#include <cassert>
#include <iostream>
#include <sstream>
#include <string>
typedef unsigned char byte;
struct __FlashStringHelper;
#define F(s) reinterpret_cast<const __FlashStringHelper *>(s)
enum { LOW, HIGH, INPUT, OUTPUT };
unsigned long clockMs = 0;
int cm[20], servoAngle = -1, beeps = 0;
unsigned long millis() { return clockMs; }
void delayMicroseconds(int) {}
void pinMode(int, int) {}
void digitalWrite(int, int) {}
unsigned long pulseIn(int pin, int, unsigned long limit) {
  unsigned long us = cm[pin] * 58UL;
  return us > limit ? 0 : us;
}
void tone(int, int, int) { beeps++; }
struct FakeSerial {
  std::ostringstream out;
  void begin(long) {}
  void print(const __FlashStringHelper *s) { out << reinterpret_cast<const char *>(s); }
  void print(int n) { out << n; }
  void println(int n) { out << n << "\n"; }
} Serial;

struct Servo { void attach(int) {} void write(int a) { servoAngle = a; } };
#include "../smart_parking/smart_parking.ino"

void run(unsigned long ms) { for (unsigned long t = clockMs + ms; clockMs < t; clockMs++) loop(); }
void pass(int echo) { cm[echo] = 5; run(800); cm[echo] = 200; run(800); }

int main() {
  for (int &c : cm) c = 200;
  setup();
  run(1000);
  assert(parked == 0 && servoAngle == GATE_SHUT);

  cm[ENTRY_ECHO] = 5; run(400);                       // one car counts once
  assert(parked == 1 && servoAngle == GATE_OPEN);
  cm[ENTRY_ECHO] = 200; run(3000);
  assert(servoAngle == GATE_OPEN);                    // still inside 4 seconds
  run(1500);
  assert(servoAngle == GATE_SHUT && parked == 1);

  cm[ENTRY_ECHO] = 5; run(9000);                      // stalled under the gate
  assert(parked == 2 && servoAngle == GATE_OPEN);
  cm[ENTRY_ECHO] = 200; run(500);
  assert(servoAngle == GATE_SHUT);

  pass(ENTRY_ECHO); run(4000);
  assert(parked == 3 && beeps == 0);
  pass(ENTRY_ECHO);                                   // full: buzzer, no gate
  assert(parked == 3 && beeps == 1 && servoAngle == GATE_SHUT);

  pass(EXIT_ECHO);
  assert(parked == 2);
  pass(ENTRY_ECHO);
  assert(parked == 3 && beeps == 1);

  for (int i = 0; i < 5; i++) pass(EXIT_ECHO);        // never below zero
  assert(parked == 0);

  run(4000);
  while (!entryTurn) run(1);                          // a single stray echo is ignored
  cm[ENTRY_ECHO] = 5; run(61); cm[ENTRY_ECHO] = 200; run(1000);
  assert(parked == 0);
  std::cout << Serial.out.str() << "All checks passed\n";
}
