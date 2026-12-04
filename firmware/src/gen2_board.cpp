#include <Arduino.h>
#include <Wire.h>
#include <math.h>
#include "gen2_board.h"
#include "bmi270.h"
#include "imu_readings.h"

namespace Gen2 {
namespace {
constexpr int ExternalSda = 4;
constexpr int ExternalScl = 5;
constexpr int ImuSda = 8;
constexpr int ImuScl = 9;
constexpr int HubResetA = 15;
constexpr int HubResetB = 16;
constexpr int PowerFault = 1;
constexpr int SmartEnable = 6;
constexpr int SmartFault = 7;
constexpr int AudioEnable = 21;
constexpr int CameraEnable = 47;
constexpr int SpiSelect = 39;
constexpr uint8_t ImuAddress = BMI2_I2C_PRIM_ADDR;
constexpr uint16_t AdsSingleShot = 0x83E3; // ±4.096 V, 860 SPS, comparator disabled.

struct PressureRoute {
    uint8_t address;
    uint8_t hub;
    uint8_t channel;
};

TwoWire imuBus(1);
bmi2_dev imu{};
bool externalBusReady = false;
bool imuBusReady = false;
bool imuReady = false;
int8_t imuError = BMI2_OK;
uint32_t imuPolledAt = 0;
uint32_t imuRetryAt = 0;
ImuReadings imuSample{};

PressureRoute routes[2] = {{0x48, 0, 0}, {0x49, 0, 0}};
PressureSample values[8];
uint32_t generation = 0;
uint8_t nextSlot = 0;
int pendingSlot = -1;
uint32_t conversionAt = 0;
uint32_t retryAt[8] = {};
uint32_t wireErrors = 0;
uint32_t hubRecoveries = 0;
uint32_t lastResetAt = 0;

bool writeRegister(TwoWire& bus, uint8_t address, uint8_t reg, const uint8_t* data, size_t size) {
    bus.beginTransmission(address);
    if (bus.write(reg) != 1 || bus.write(data, size) != size) {
        bus.endTransmission();
        return false;
    }
    return bus.endTransmission() == 0;
}

bool readRegister(TwoWire& bus, uint8_t address, uint8_t reg, uint8_t* data, size_t size) {
    bus.beginTransmission(address);
    bus.write(reg);
    if (bus.endTransmission(false) != 0) return false;
    if (bus.requestFrom(address, size, true) != size) return false;
    for (size_t i = 0; i < size; ++i) data[i] = bus.read();
    return true;
}

void resetHubs() {
    // Carrier transistors invert these GPIOs. High physically asserts RESET_N.
    digitalWrite(HubResetA, HIGH);
    digitalWrite(HubResetB, HIGH);
    delayMicroseconds(10);
    digitalWrite(HubResetA, LOW);
    digitalWrite(HubResetB, LOW);
    lastResetAt = millis();
}

uint8_t setHub(uint8_t address, uint8_t value) {
    Wire.beginTransmission(address);
    Wire.write(value);
    return Wire.endTransmission();
}

bool closeHub(const PressureRoute& route) {
    if (!route.hub || setHub(route.hub, 0) == 0) return true;
    // Clear the active switch electrically if the selected downstream holds SDA.
    resetHubs();
    ++hubRecoveries;
    return false;
}

void fault(uint8_t slot, const char* reason, uint32_t now) {
    ++wireErrors;
    values[slot] = {++generation, 0, -1, reason};
    retryAt[slot] = now + 250;
}

bool withPressureRoute(const PressureRoute& route, bool reading, uint16_t& word) {
    if (route.hub) {
        const uint8_t error = setHub(route.hub, uint8_t(1U << route.channel));
        if (error) {
            if (error != 2) closeHub(route);
            return false;
        }
    }
    uint8_t bytes[2] = {uint8_t(word >> 8), uint8_t(word)};
    bool ok = reading
        ? readRegister(Wire, route.address, 0, bytes, sizeof(bytes))
        : writeRegister(Wire, route.address, 1, bytes, sizeof(bytes));
    const bool closed = closeHub(route);
    if (ok && reading) word = (uint16_t(bytes[0]) << 8) | bytes[1];
    return ok && closed;
}

void tickPressure(uint8_t mask, uint32_t now) {
    if (!externalBusReady) return;
    if (pendingSlot >= 0) {
        if (now - conversionAt < 3) return;
        const uint8_t slot = pendingSlot;
        pendingSlot = -1;
        if (!(mask & (1 << slot))) return;
        uint16_t sample = 0;
        if (!withPressureRoute(routes[slot / 4], true, sample)) {
            fault(slot, "ads1115_read_failed", now);
            return;
        }
        // PGA is 125 µV/count. The RevA FSR is to ground, so force lowers the voltage.
        const int millivolts = constrain((int16_t(sample) + 4) / 8, 0, 3300);
        const int raw = ((3300 - millivolts) * 4095 + 1650) / 3300;
        values[slot] = {++generation, raw, millivolts, nullptr};
        return;
    }
    for (uint8_t i = 0; i < 8; ++i) {
        const uint8_t slot = nextSlot;
        nextSlot = (nextSlot + 1) % 8;
        if (!(mask & (1 << slot))) continue;
        if (retryAt[slot] && int32_t(now - retryAt[slot]) < 0) continue;
        retryAt[slot] = 0;
        uint16_t configuration = AdsSingleShot | ((4 + slot % 4) << 12);
        if (withPressureRoute(routes[slot / 4], false, configuration)) {
            pendingSlot = slot;
            conversionAt = millis();
        } else {
            fault(slot, "ads1115_start_failed", now);
        }
        // One bounded bus operation per call, including when a device is absent.
        return;
    }
}

BMI2_INTF_RETURN_TYPE imuRead(uint8_t reg, uint8_t* bytes, uint32_t size, void*) {
    return readRegister(imuBus, ImuAddress, reg, bytes, size) ? 0 : -1;
}

BMI2_INTF_RETURN_TYPE imuWrite(uint8_t reg, const uint8_t* bytes, uint32_t size, void*) {
    return writeRegister(imuBus, ImuAddress, reg, bytes, size) ? 0 : -1;
}

void imuDelay(uint32_t usec, void*) {
    if (usec >= 1000) delay(usec / 1000);
    if (usec % 1000) delayMicroseconds(usec % 1000);
}

int8_t initializeImu() {
    imu = {};
    imu.intf = BMI2_I2C_INTF;
    imu.read = imuRead;
    imu.write = imuWrite;
    imu.delay_us = imuDelay;
    imu.read_write_len = 24;
    imu.intf_ptr = &imuBus;
    int8_t result = bmi270_init(&imu);
    if (result != BMI2_OK) return result;

    bmi2_sens_config config[2] = {};
    config[0].type = BMI2_ACCEL;
    config[1].type = BMI2_GYRO;
    result = bmi270_get_sensor_config(config, 2, &imu);
    if (result != BMI2_OK) return result;
    config[0].cfg.acc.odr = BMI2_ACC_ODR_50HZ;
    config[0].cfg.acc.range = BMI2_ACC_RANGE_4G;
    config[1].cfg.gyr.odr = BMI2_GYR_ODR_50HZ;
    config[1].cfg.gyr.range = BMI2_GYR_RANGE_500;
    result = bmi270_set_sensor_config(config, 2, &imu);
    if (result != BMI2_OK) return result;
    const uint8_t sensors[]{BMI2_ACCEL, BMI2_GYRO};
    return bmi270_sensor_enable(sensors, 2, &imu);
}

void tickImu(uint32_t now) {
    if (!imuBusReady) return;
    if (!imuReady) {
        if (int32_t(now - imuRetryAt) < 0) return;
        imuError = initializeImu();
        imuReady = imuError == BMI2_OK;
        imuRetryAt = millis() + 5000;
        return;
    }
    if (now - imuPolledAt < 20) return;
    imuPolledAt = now;
    bmi2_sens_data sample{};
    imuError = bmi2_get_sensor_data(&sample, &imu);
    if (imuError == BMI2_OK) {
        imuSample.update(sample, now);
    } else {
        imuSample = {};
        imuReady = false;
        imuRetryAt = now + 5000;
    }
}

bool parseRoutes(JsonVariantConst input, PressureRoute (&parsed)[2], String& error) {
    const auto bank = input["banks"].as<JsonArrayConst>();
    if (bank.size() != 2) {
        error = "Provide exactly two pressure banks for legacy mux ports 0..7";
        return false;
    }
    int i = 0;
    for (JsonObjectConst item : bank) {
        const int address = item["address"] | -1;
        const int hub = item["mux_address"] | 0;
        const int channel = item["channel"] | -1;
        if (!item["address"].is<int>() || (address != 0x48 && address != 0x49) ||
            (!item["mux_address"].isNull() && !item["mux_address"].is<int>()) ||
            (hub != 0 && hub != 0x70 && hub != 0x71) ||
            (hub && (!item["channel"].is<int>() || channel < 0 || channel > 7)) ||
            (!hub && !item["channel"].isNull())) {
            error = "Each bank requires address 72 or 73, and either no mux or mux_address 112/113 with channel 0..7";
            return false;
        }
        parsed[i++] = {uint8_t(address), uint8_t(hub), uint8_t(hub ? channel : 0)};
    }
    const auto& a = parsed[0];
    const auto& b = parsed[1];
    if (i != 2 || (a.address == b.address && (!a.hub || !b.hub ||
        (a.hub == b.hub && a.channel == b.channel)))) {
        error = "Duplicate addresses require two separate hub channels";
        return false;
    }
    return true;
}

void encodeRoutes(JsonArray out, const PressureRoute (&table)[2]) {
    for (const auto& route : table) {
        auto row = out.add<JsonObject>();
        row["address"] = route.address;
        if (route.hub) {
            row["mux_address"] = route.hub;
            row["channel"] = route.channel;
        }
    }
}
}

void disarm() {
    digitalWrite(SmartEnable, LOW);
    digitalWrite(AudioEnable, LOW);
    digitalWrite(CameraEnable, LOW);
}

void begin(Preferences& preferences) {
    for (int pin : {SmartEnable, AudioEnable, CameraEnable}) pinMode(pin, OUTPUT);
    disarm();
    pinMode(SpiSelect, OUTPUT);
    digitalWrite(SpiSelect, HIGH);
    pinMode(PowerFault, INPUT);
    pinMode(SmartFault, INPUT_PULLUP);
    for (int pin : {HubResetA, HubResetB}) pinMode(pin, OUTPUT);
    resetHubs();
    externalBusReady = Wire.begin(ExternalSda, ExternalScl, 100000);
    Wire.setTimeOut(8);
    imuBusReady = imuBus.begin(ImuSda, ImuScl, 100000);
    imuBus.setTimeOut(8);

    JsonDocument stored;
    String error;
    PressureRoute parsed[2]{};
    const String saved = preferences.getString("gen2_paths", "");
    if (saved.length() && !deserializeJson(stored, saved) && parseRoutes(stored, parsed, error)) {
        routes[0] = parsed[0];
        routes[1] = parsed[1];
    }
}

void tick(uint8_t pressureMask) {
    const uint32_t now = millis();
    tickImu(now);
    tickPressure(pressureMask, now);
}

const PressureSample& pressure(uint8_t index) { return values[index]; }

bool savePressureRoutes(JsonVariantConst input, Preferences& preferences, String& error) {
    PressureRoute parsed[2]{};
    if (!parseRoutes(input, parsed, error)) return false;
    JsonDocument record;
    encodeRoutes(record["banks"].to<JsonArray>(), parsed);
    String payload;
    serializeJson(record, payload);
    if (preferences.putString("gen2_paths", payload) != payload.length()) {
        error = "Could not save pressure paths";
        return false;
    }
    routes[0] = parsed[0];
    routes[1] = parsed[1];
    pendingSlot = -1;
    for (auto& value : values) value = {};
    for (auto& at : retryAt) at = 0;
    resetHubs();
    return true;
}

void status(JsonObject out) {
    out["generation"] = 2;
    out["target"] = Target;
    out["chip"] = Chip;
    static const uint32_t flashBytes = ESP.getFlashChipSize();
    out["flash_bytes"] = flashBytes;
    out["psram_heap_bytes"] = ESP.getPsramSize();
    out["power_fault"] = digitalRead(PowerFault) == LOW;
    out["uart_fault"] = digitalRead(SmartFault) == LOW;
    out["external_i2c_ready"] = externalBusReady;
    out["external_i2c_errors"] = wireErrors;
    out["hub_resets"] = hubRecoveries;
    out["bus_last_reset_ms"] = lastResetAt;
    encodeRoutes(out["pressure_banks"].to<JsonArray>(), routes);
    auto sensor = out["imu"].to<JsonObject>();
    sensor["model"] = "BMI270";
    const uint32_t now = millis();
    const bool sampleValid = imuReady && imuSample.valid(now);
    sensor["valid"] = sampleValid;
    sensor["error"] = imuError;
    if (!sampleValid) return;
    sensor["age_ms"] = imuSample.age(now);
    sensor["sample_ms"] = now - imuSample.age(now);
    const float inclination = imuSample.inclination();
    if (isfinite(inclination)) sensor["inclination_deg"] = inclination;
    else sensor["inclination_deg"] = nullptr;
    const float accScale = 4.0f / 32768.0f;
    const float gyroScale = 500.0f / 32768.0f;
    auto acc = sensor["accel_g"].to<JsonArray>();
    acc.add(imuSample.acc.x * accScale);
    acc.add(imuSample.acc.y * accScale);
    acc.add(imuSample.acc.z * accScale);
    auto gyr = sensor["gyro_deg_s"].to<JsonArray>();
    gyr.add(imuSample.gyr.x * gyroScale);
    gyr.add(imuSample.gyr.y * gyroScale);
    gyr.add(imuSample.gyr.z * gyroScale);
}
}
