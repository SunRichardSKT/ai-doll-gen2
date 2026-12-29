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
void inspect(uint8_t mask);
void live(JsonObject out);
bool savePoseReference(const String& action, Preferences& preferences, String& error);
#ifdef GEN2_HEARTBEAT_BENCH
void tickHeartbeatBench(bool allowed);
#ifdef GEN2_REVE
bool osPose(int& angle);
bool inspecting();
uint32_t busResets();
const char* currentOrientation();
bool heartBusy();
const char* heartState();
void stopHeart();
bool checkHeart();
bool pulse(bool soft);
void serviceHeart();
#endif
#endif
void disarm();
bool powerFault();
const PressureSample& pressure(uint8_t index);
void status(JsonObject out);
bool savePressureRoutes(JsonVariantConst input, Preferences& preferences, String& error);
}
