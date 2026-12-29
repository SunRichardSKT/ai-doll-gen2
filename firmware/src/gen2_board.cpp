#include <Arduino.h>
#include <Wire.h>
#include <math.h>
#include "gen2_board.h"
#include "bmi270.h"
#include "pose_tracker.h"
#include "reve_expander.h"
#ifdef GEN2_HEARTBEAT_BENCH
#include "heartbeat_bench.h"
#endif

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
uint32_t imuStartedAt = 0;
bool imuStalled = false;
PoseTracker pose;
GravityVector reference{};

PressureRoute routes[2] = {{0x48, 0, 0}, {0x49, 0, 0}};
PressureSample values[8];
uint32_t generation = 0;
struct BankState {
    int pending = -1;
    uint8_t next = 0;
    uint32_t started = 0, failedAt = 0, retryMs = 0;
};
BankState banks[2];
struct PortStats {
    uint32_t updated = 0, samples = 0, failures = 0;
    int low = 4095, high = 0;
};
PortStats stats[8];
uint8_t nextBank = 0, physicalMask = 0, inspectionMask = 0;
uint32_t inspectionAt = 0;
constexpr uint32_t InspectionMs = 60000;
uint32_t inspectionLeft(uint32_t now) {
    return inspectionMask && now-inspectionAt < InspectionMs ? InspectionMs-(now-inspectionAt) : 0;
}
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
    if (bus.write(reg) != 1) { bus.endTransmission(); return false; }
    if (bus.endTransmission(false) != 0) return false;
    if (bus.requestFrom(address, size, true) != size) return false;
    for (size_t i = 0; i < size; ++i) data[i] = bus.read();
    return true;
}

#ifdef GEN2_HEARTBEAT_BENCH
struct DrvRegisters {
    static bool read(uint8_t reg, uint8_t& value) {
        if (readRegister(Wire, 0x5A, reg, &value, 1)) return true;
        ++wireErrors;
        return false;
    }
    static bool write(uint8_t reg, uint8_t value) {
        if (writeRegister(Wire, 0x5A, reg, &value, 1)) return true;
        ++wireErrors;
        return false;
    }
};
HeartbeatBench<DrvRegisters> heartbeat;
#endif

void resetHubs() {
#ifdef GEN2_HEARTBEAT_BENCH
    // Carrier reset B also drives the directly connected DRV2605L EN pin.
    heartbeat.cancel("bus_reset");
#endif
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

void fault(uint8_t index, uint8_t mask, const char* reason, uint32_t now) {
    ++wireErrors;
    auto& bank = banks[index];
    bank.pending = -1;
    bank.failedAt = now;
    bank.retryMs = !bank.retryMs ? 250 : (bank.retryMs >= 1000 ? 2000 : bank.retryMs*2);
    // All four inputs depend on the same converter. Close active touches once.
    for (uint8_t slot=index*4; slot<index*4+4; ++slot) {
        if (!(mask & (1U << slot))) continue;
        values[slot] = {++generation, 0, -1, reason};
        stats[slot].updated = now;
        if (inspectionMask & (1U << slot)) ++stats[slot].failures;
    }
}

enum class Conversion { Ok, Busy, Mismatch, Failed };
Conversion withPressureRoute(const PressureRoute& route, bool reading, uint16_t& word) {
    if (route.hub) {
        const uint8_t error = setHub(route.hub, uint8_t(1U << route.channel));
        if (error) {
            if (error != 2) closeHub(route);
            return Conversion::Failed;
        }
    }
    uint8_t bytes[2] = {uint8_t(word >> 8), uint8_t(word)};
    Conversion result = Conversion::Failed;
    if (!reading) {
        if (writeRegister(Wire, route.address, 1, bytes, 2)) result = Conversion::Ok;
    } else if (readRegister(Wire, route.address, 1, bytes, 2)) {
        // OS is zero until the requested single-shot conversion completes.
        // Detect a reset/default config or a different channel before consuming data.
        const uint16_t config = (uint16_t(bytes[0]) << 8) | bytes[1];
        if ((config ^ word) & 0x7fff) result = Conversion::Mismatch;
        else if (!(config & 0x8000)) result = Conversion::Busy;
        else if (readRegister(Wire, route.address, 0, bytes, 2)) {
            word = (uint16_t(bytes[0]) << 8) | bytes[1];
            result = Conversion::Ok;
        }
    }
    return closeHub(route) ? result : Conversion::Failed;
}

void tickPressure(uint8_t mask, uint32_t now) {
    if (!externalBusReady) return;
    // Independent ADCs can convert concurrently. Select at most one route per tick.
    for (uint8_t i=0; i<2; ++i) {
        const uint8_t index = (nextBank+i)%2;
        auto& bank = banks[index];
        if (bank.pending >= 0 && !(mask & (1U << bank.pending))) bank.pending = -1;
        if (!(mask & (0x0fU << (4*index)))) { bank = {}; continue; }
        if (bank.retryMs && now-bank.failedAt < bank.retryMs) continue;
        const bool reading = bank.pending >= 0;
        if (reading && now-bank.started < 3) continue;
        if (reading && now-bank.started > 500) {
            fault(index, mask, "stale", now);
            return;
        }
        int slot = bank.pending;
        if (!reading) {
            do {
                slot = 4*index + bank.next;
                bank.next = (bank.next+1)%4;
            } while (!(mask & (1U << slot)));
        }
        nextBank = 1-index;
        uint16_t word = AdsSingleShot | ((4 + slot%4) << 12);
        const auto result = withPressureRoute(routes[index], reading, word);
        if (result == Conversion::Busy && now-bank.started < 20) return;
        if (result != Conversion::Ok) {
            fault(index, mask, result == Conversion::Busy ? "ads1115_timeout" :
                result == Conversion::Mismatch ? "ads1115_config_changed" :
                reading ? "ads1115_read_failed" : "ads1115_start_failed", now);
        } else if (!reading) {
            bank.pending = slot;
            bank.started = millis();
        } else {
            bank.pending = -1;
            bank.retryMs = 0;
            const int mv = constrain((int16_t(word) + 4) / 8, 0, 3300);
            const int raw = ((3300 - mv) * 4095 + 1650) / 3300;
            values[slot] = {++generation, raw, mv, nullptr};
            auto& port = stats[slot];
            port.updated = millis();
            if (inspectionMask & (1U << slot)) {
                ++port.samples;
                if (raw < port.low) port.low = raw;
                if (raw > port.high) port.high = raw;
            }
        }
        return;
    }
}

#ifdef GEN2_REVE
struct ExpanderIO {
    static bool read(uint8_t reg, uint8_t& value) {
        return readRegister(imuBus, 0x20, reg, &value, 1);
    }
    static bool write(uint8_t reg, uint8_t value) {
        return writeRegister(imuBus, 0x20, reg, &value, 1);
    }
};
RevEExpander<ExpanderIO> expander;
#endif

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
        imuStartedAt = millis();
        imuRetryAt = millis() + 5000;
        return;
    }
    if (now - imuPolledAt < 20) return;
    imuPolledAt = now;
    bmi2_sens_data sample{};
    imuError = bmi2_get_sensor_data(&sample, &imu);
    if (imuError == BMI2_OK) {
        imuSample.update(sample, now);
        if (sample.status & BMI2_DRDY_ACC_MASK) pose.update(imuSample, now);
        if (imuSample.valid(now)) imuStalled = false;
        const bool noData = !imuSample.hasAccel || !imuSample.hasGyro || imuSample.age(now) > 1000;
        if (now-imuStartedAt <= 1000 || !noData) return;
        imuStalled = true;
    }
    pose.invalidate();
    imuSample = {};
    imuReady = false;
    imuRetryAt = now + 5000;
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

bool powerFault() { return digitalRead(PowerFault) == LOW; }

void disarm() {
    inspect(0);
#ifdef GEN2_HEARTBEAT_BENCH
    heartbeat.cancel();
#endif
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
    if (preferences.isKey("g2_ref") && preferences.getBytesLength("g2_ref") == sizeof(reference)) {
        GravityVector storedRef{};
        if (preferences.getBytes("g2_ref", &storedRef, sizeof(storedRef)) == sizeof(storedRef)
            && storedRef.plausible()) reference = storedRef;
    }

    JsonDocument stored;
    String error;
    PressureRoute parsed[2]{};
    const String saved = preferences.getString("gen2_paths", "");
    if (saved.length() && !deserializeJson(stored, saved) && parseRoutes(stored, parsed, error)) {
        routes[0] = parsed[0];
        routes[1] = parsed[1];
    }
}

void inspect(uint8_t mask) {
    inspectionMask = mask;
    inspectionAt = millis();
    if (!mask) return;
    for (auto& port : stats) {
        port.samples = 0;
        port.failures = 0;
        port.high = 0;
        port.low = 4095;
    }
    for (uint8_t i=0; i<8; ++i) {
        if (!(mask & (1U << i))) continue;
        if (!(physicalMask & (1U << i))) values[i] = {};
        banks[i/4].retryMs = 0;
    }
}

void tick(uint8_t pressureMask) {
    tickImu(millis());
#ifdef GEN2_REVE
    if (imuBusReady) expander.tick(millis());
#endif
    const uint32_t now = millis();
    if (!inspectionLeft(now) || powerFault()) inspectionMask = 0;
    // A newly enabled input must start with its own conversion, never a diagnostic sample.
    const uint8_t added = pressureMask & ~physicalMask;
    for (uint8_t i=0; i<8; ++i) {
        if (!(added & (1U << i))) continue;
        values[i] = {};
        if (banks[i/4].pending == i) banks[i/4].pending = -1;
        banks[i/4].retryMs = 0;
    }
    physicalMask = pressureMask;
    tickPressure(pressureMask | inspectionMask, now);
}

bool savePoseReference(const String& action, Preferences& preferences, String& error) {
    if (action == "clear") {
        if (preferences.isKey("g2_ref") && !preferences.remove("g2_ref")) {
            error = "参考姿态清除失败"; return false;
        }
        reference = {};
        return true;
    }
    if (action != "capture") { error = "Expected capture or clear"; return false; }
    const uint32_t now = millis();
    if (!imuReady || !imuSample.valid(now) || !pose.stable(now)) {
        error = "请让核心静止约一秒，等姿态稳定后再记录"; return false;
    }
    const auto saved = pose.gravity();
    if (!saved.plausible() || preferences.putBytes("g2_ref", &saved, sizeof(saved)) != sizeof(saved)) {
        error = "参考姿态保存失败"; return false;
    }
    reference = saved;
    return true;
}

#ifdef GEN2_HEARTBEAT_BENCH
#ifdef GEN2_REVE
bool osPose(int& angle) {
    angle = -1;
    if (!imuReady || !imuSample.valid(millis()) || !reference.plausible()) return false;
    if (pose.stable(millis())) angle = int(roundf(pose.gravity().angleTo(reference)));
    return true;
}
bool inspecting() { return inspectionLeft(millis())!=0; }
uint32_t busResets() { return hubRecoveries; }
const char* currentOrientation() {
    if (!imuReady || !imuSample.valid(millis())) return "unknown";
    return pose.stable(millis()) ? pose.orientation() : "moving";
}
bool heartBusy() { return heartbeat.active(); }
const char* heartState() { return heartbeat.state(); }
void stopHeart() { heartbeat.cancel(); }
bool checkHeart() { return !powerFault() && externalBusReady && heartbeat.probe(); }
bool pulse(bool soft) { return !powerFault() && externalBusReady && heartbeat.pair(millis(),soft); }
void serviceHeart() {
    if (powerFault()) { heartbeat.cancel("power_fault"); return; }
    if (heartbeat.active()) heartbeat.tick(millis(),false,externalBusReady);
}
#endif
void tickHeartbeatBench(bool allowed) {
    // Called after pressure sampling has closed its mux channel.
    if (powerFault()) { heartbeat.cancel("power_fault"); return; }
    heartbeat.tick(millis(), digitalRead(BootButton) == LOW, allowed && externalBusReady);
}
#endif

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
    for (auto& bank : banks) bank = {};
    for (auto& port : stats) port = {};
    inspect(0);
    for (auto& value : values) value = {};
    resetHubs();
    return true;
}

void status(JsonObject out) {
    out["generation"] = 2;
#ifdef GEN2_REVE
    out["carrier"] = "RevE";
    auto aux = out["expander"].to<JsonObject>();
    const bool available = expander.valid(millis());
    aux["valid"] = available;
    aux["errors"] = expander.errors();
    if (available) aux["inputs"] = expander.inputs();
    else aux["inputs"] = nullptr;
#endif
    out["target"] = Target;
    out["chip"] = Chip;
    static const uint32_t flashBytes = ESP.getFlashChipSize();
    out["flash_bytes"] = flashBytes;
    out["psram_heap_bytes"] = ESP.getPsramSize();
    out["power_fault"] = powerFault();
    out["uart_fault_n"] = digitalRead(SmartFault);
    // R24 holds FAULT_N low with J5 disconnected. Its load is not enabled.
    out["uart_fault"] = nullptr;
    out["uart_enabled"] = false;
    out["sda_low"] = digitalRead(ExternalSda) == LOW;
    out["scl_low"] = digitalRead(ExternalScl) == LOW;
    out["external_i2c_ready"] = externalBusReady;
    out["external_i2c_errors"] = wireErrors;
    out["hub_resets"] = hubRecoveries;
    out["bus_last_reset_ms"] = lastResetAt;
#ifdef GEN2_HEARTBEAT_BENCH
    auto bench = out["heartbeat_bench"].to<JsonObject>();
    bench["state"] = heartbeat.state();
    bench["active"] = heartbeat.active();
    bench["pairs"] = heartbeat.pairs();
#endif
    encodeRoutes(out["pressure_banks"].to<JsonArray>(), routes);
    auto sensor = out["imu"].to<JsonObject>();
    sensor["model"] = "BMI270";
    const uint32_t now = millis();
    const bool sampleValid = imuReady && imuSample.valid(now);
    sensor["valid"] = sampleValid;
    sensor["stalled"] = imuStalled;
    const bool stable = sampleValid && pose.stable(now);
    sensor["stable"] = stable;
    sensor["reference_saved"] = reference.plausible();
    sensor["orientation"] = !sampleValid ? "unknown" : stable ? pose.orientation() : "moving";
    if (stable && reference.plausible()) sensor["relative_deg"] = pose.gravity().angleTo(reference);
    else sensor["relative_deg"] = nullptr;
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

void live(JsonObject out) {
    status(out);
    const uint32_t now = millis();
    const uint32_t left = inspectionLeft(now);
    const uint8_t mask = physicalMask | (left ? inspectionMask : 0);
    out["inspection_ms"] = left;
    out["inspection_mask"] = left ? inspectionMask : 0;
    out["physical_mask"] = physicalMask;
    auto ports = out["ports"].to<JsonArray>();
    for (uint8_t i=0; i<8; ++i) {
        const auto& value = values[i];
        const auto& port = stats[i];
        auto row = ports.add<JsonObject>();
        row["port"] = i;
        const bool requested = mask & (1U << i);
        const uint32_t age = now - port.updated;
        const bool valid = requested && externalBusReady && value.sequence && !value.fault && age <= 500;
        row["quality"] = !requested ? "off" : !externalBusReady ? "i2c_unavailable" :
            !value.sequence ? "waiting" : value.fault ? value.fault : valid ? "ok" : "stale";
        if (valid) {
            row["raw"] = value.raw;
            row["mv"] = value.millivolts;
            row["age_ms"] = age;
        }
        row["samples"] = port.samples;
        row["failures"] = port.failures;
        if (port.samples) {
            row["min_raw"] = port.low;
            row["max_raw"] = port.high;
        }
    }
}
}
