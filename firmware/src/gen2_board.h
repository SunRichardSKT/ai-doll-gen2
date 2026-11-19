#pragma once

#include <ArduinoJson.h>
#include <Preferences.h>

namespace Gen2 {
constexpr int StatusLed = 38;
constexpr int BootButton = 0;
constexpr char Chip[] = "esp32s3";
constexpr char Target[] = "ai-doll-gen2-reva";

struct PressureSample {
    uint32_t sequence;
    int raw;
    int millivolts;
    const char* fault;

    PressureSample(uint32_t sequence = 0, int raw = 0, int millivolts = -1,
                   const char* fault = nullptr)
        : sequence(sequence), raw(raw), millivolts(millivolts), fault(fault) {}
};

void begin(Preferences& preferences);
void tick(uint8_t pressureMask);
void disarm();
const PressureSample& pressure(uint8_t index);
void status(JsonObject out);
bool savePressureRoutes(JsonVariantConst input, Preferences& preferences, String& error);
}
