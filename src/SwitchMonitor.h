// SwitchMonitor.h
#ifndef SWITCH_MONITOR_H
#define SWITCH_MONITOR_H

#include <Arduino.h>

class SwitchMonitor {
 private:
  int _pinSet, _pinDown, _pinUp;
  unsigned long _lastTime = 0;
  unsigned long _interval;

 public:
  SwitchMonitor(int pinSet, int pinDown, int pinUp,
                unsigned long intervalMs = 200)
      : _pinSet(pinSet),
        _pinDown(pinDown),
        _pinUp(pinUp),
        _interval(intervalMs) {}

  void begin() {
    Serial.begin(9600);
    pinMode(_pinSet, INPUT);
    pinMode(_pinDown, INPUT);
    pinMode(_pinUp, INPUT);
  }

  void update() {
    unsigned long now = millis();
    if (now - _lastTime >= _interval) {
      _lastTime = now;
      Serial.print("[MONITOR] SET(13):");
      Serial.print((digitalRead(_pinSet) == LOW) ? "ON(0V) " : "OFF(5V)");
      Serial.print(" | DOWN(12):");
      Serial.print((digitalRead(_pinDown) == LOW) ? "ON(0V)" : "OFF(5V)");
      Serial.print(" | UP(11):");
      Serial.println((digitalRead(_pinUp) == LOW) ? "ON(0V)" : "OFF(5V)");
    }
  }
};

#endif