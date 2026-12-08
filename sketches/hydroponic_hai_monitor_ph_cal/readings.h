#pragma once
#include <Arduino.h>

struct Reading {
  static constexpr uint32_t STALE_MS = 8000;
  float value = NAN;
  uint32_t updated = 0;
  bool attempted = false;

  void set(float sample, uint32_t now) {
    value = sample;
    updated = now;
    attempted = true;
  }

  const char* status(uint32_t now) const {
    if (!attempted) return "waiting";
    if (!isfinite(value)) return "unavailable";
    if (now - updated >= STALE_MS) return "stale";
    return "ok";
  }

  bool fresh(uint32_t now) const {
    return attempted && isfinite(value) && now - updated < STALE_MS;
  }
};

extern Reading airTemp, humidity, waterTemp, level, tds, ec, ph, phMv, light[6];
extern bool analogUsesFallback;
extern float analogTemp;
