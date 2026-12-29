// Host-side peripheral models used by test_core_sampling.py.
#include <array>
#include <cassert>
#include <cstdint>
#include <cstring>
#include "heartbeat_bench.h"
using Gen2::HeartbeatBench;

constexpr int HIGH = 1;
constexpr int LOW = 0;
uint32_t clockMs = 0;
uint32_t millis() { return clockMs; }
void delayMicroseconds(int) {}
int constrain(int value, int low, int high) {
    return value < low ? low : value > high ? high : value;
}

class TwoWire {
public:
    std::array<bool, 2> present{true, true};
    std::array<bool, 2> wedgeNextRead{};
    uint8_t selected = 0;
    bool wedged = false;
    bool direct = true, busy = false, changed = false;
    std::array<uint8_t, 256> drv{};
    uint32_t firedAt = 0;
    int fires = 0, writes = 0;
    bool failNextRead = false, stuckGo = false, rejectStandby = false, ignoreStart = false;

    void beginTransmission(uint8_t address) { target = address; written = 0; }
    size_t write(uint8_t byte) { return write(&byte, 1); }
    size_t write(const uint8_t* source, size_t length) {
        assert(written + length <= bytes.size());
        std::memcpy(bytes.data() + written, source, length);
        written += length;
        return length;
    }
    uint8_t endTransmission(bool stop = true) {
        if (wedged) return 5;
        if (target == 0x5A) {
            assert(selected == 0 && written == (stop ? 2U : 1U));
            if (!stop) return 0;
            if (rejectStandby && bytes[0] == 1 && bytes[1] == 0x40) return 2;
            ++writes;
            drv[bytes[0]] = bytes[1];
            if (bytes[0] == 1 && bytes[1] == 0x40) drv[12] = 0;
            if (bytes[0] == 12 && bytes[1]) {
                if (ignoreStart) { drv[12] = 0; return 0; }
                assert(drv[1] == 0 && drv[3] == 3 && drv[0x17] == 0x8A);
                assert(drv[4] == 7 && drv[5] == 0x8F && drv[7] == 0);
                assert(drv[0x1A] == 0x36 && drv[0x1D] == 0xA0);
                firedAt = millis();
                ++fires;
            }
            return 0;
        }
        if (target == 0x70) {
            assert(written == 1 && (bytes[0] == 0 || bytes[0] == 1 || bytes[0] == 2));
            selected = bytes[0];
            return 0;
        }
        const int bank = selectedBank();
        if (!present[bank]) return 2;
        if (stop) {
            assert(written == 3 && bytes[0] == 1 && (bytes[1] & 0xc0) == 0xc0 && bytes[2] == 0xe3);
            input[bank] = (bytes[1] >> 4) & 3;
            started[bank] = millis();
        } else {
            assert(written == 1 && bytes[0] <= 1);
        }
        return 0;
    }
    size_t requestFrom(uint8_t address, size_t length, bool stop) {
        if (address == 0x5A) {
            assert(target == address && length == 1 && stop && !selected);
            if (failNextRead) { failNextRead = false; return 0; }
            if (!stuckGo && millis() - firedAt >= 300) drv[12] = 0;
            bytes[0] = drv[bytes[0]];
            readAt = 0;
            return 1;
        }
        assert(address == target && length == 2 && stop);
        const int bank = selectedBank();
        assert(millis() - started[bank] >= 3);
        if (wedgeNextRead[bank]) {
            wedgeNextRead[bank] = false;
            wedged = true;
            present[bank] = false;
            return 0;
        }
        const int config = (busy ? 0x43e3 : 0xc3e3) | (input[bank] << 12);
        const int counts = bytes[0] ? (changed ? 0x8583 : config) : millivoltsFor(bank * 4 + input[bank]) * 8;
        bytes[0] = counts >> 8;
        bytes[1] = counts & 0xff;
        readAt = 0;
        return 2;
    }
    int read() { assert(readAt < 2); return bytes[readAt++]; }
    static int millivoltsFor(int slot) {
        const int readings[] = {3300,1650,300,0,2700,2100,1900,400};
        return readings[slot];
    }

private:
    uint8_t target = 0;
    size_t written = 0, readAt = 0;
    std::array<uint8_t, 3> bytes{};
    std::array<int, 2> input{};
    std::array<uint32_t, 2> started{};

    int selectedBank() const {
        if (direct) {
            assert(!selected && (target == 0x48 || target == 0x49));
            return target-0x48;
        }
        assert(target == 0x48 && (selected == 1 || selected == 2));
        return selected - 1;
    }
} Wire;

void digitalWrite(int pin, int level) {
    if (pin == 15 && level == HIGH) {
        Wire.selected = 0;
        Wire.wedged = false;
    }
}

bool externalBusReady = true;
void tickImu(uint32_t) {}
bool powerProblem = false;
bool powerFault() { return powerProblem; }
#include "pressure_driver.inc"

void advance(uint32_t duration, bool down = false, bool allowed = true) {
    for (uint32_t i = 0; i < duration; ++i) {
        clockMs++;
        tickPressure(0xff, clockMs);
#ifdef GEN2_HEARTBEAT_BENCH
        heartbeat.tick(clockMs, down, allowed);
#endif
        assert(Wire.selected == 0);
    }
}

int main() {
    clockMs = 0xfffffff0;
    inspect(0xff);
    for (int i=0; i<120; ++i) { ++clockMs; tick(0); }
    for (int i=0; i<8; ++i) {
        assert(!values[i].fault && values[i].millivolts == Wire.millivoltsFor(i));
        assert(stats[i].samples > 3 && stats[i].low == stats[i].high);
    }
    assert(values[0].raw==0 && values[1].raw==2048 && values[2].raw==3723 && values[3].raw==4095);
    assert(inspectionLeft(clockMs)==59880);
    clockMs += 59880;
    tick(0);
    assert(!inspectionMask && !inspectionLeft(clockMs));
    inspect(0x0f);
    powerProblem=true;
    tick(0);
    assert(!inspectionMask);
    powerProblem=false;
    tick(1);
    assert(values[0].sequence==0);
    for(int i=0; i<8; ++i) { ++clockMs; tick(1); }
    assert(values[0].sequence);
    Wire.present[1]=false;
    advance(80);
    for (int i=0;i<4;++i) assert(!values[i].fault && values[i+4].fault);
    Wire.present[1]=true;
    advance(300);
    assert(!values[4].fault);
    Wire.busy=true;
    advance(32);
    assert(!strcmp(values[2].fault,"ads1115_timeout"));
    Wire.busy=false;
    advance(290);
    Wire.changed=true;
    advance(20);
    assert(!strcmp(values[6].fault,"ads1115_config_changed"));
    Wire.changed=false;
    advance(300);
    tick(0);
    Wire.direct=false;
    routes[0] = {0x48, 0x70, 0};
    routes[1] = {0x48, 0x70, 1};
    advance(80);
    for (int slot = 0; slot < 8; ++slot) {
        assert(values[slot].sequence && !values[slot].fault);
        assert(values[slot].millivolts == Wire.millivoltsFor(slot));
    }

    const uint32_t healthySequence = values[0].sequence;
    Wire.wedgeNextRead[1] = true;
    advance(80);
    assert(hubRecoveries == 1 && !Wire.wedged);
    assert(values[0].sequence > healthySequence && !values[0].fault);
    for (int slot = 4; slot < 8; ++slot) assert(values[slot].fault);

    Wire.present[1] = true;
    advance(300);
    for (int slot = 0; slot < 8; ++slot) {
        assert(!values[slot].fault && values[slot].millivolts == Wire.millivoltsFor(slot));
    }
#ifdef GEN2_HEARTBEAT_BENCH
    const auto press = [](int ms) { advance(ms, true); advance(1); };
    const auto state = [](const char* expected) { assert(!strcmp(heartbeat.state(), expected)); };
    Wire.drv[0x1A] = 0xB6;
    Wire.drv[0x1D] = 0x80;
    heartbeat.cancel();
    press(150); // held at boot
    press(20);
    press(3100); // setup gesture
    advance(100, true, false);
    advance(1);
    assert(Wire.writes == 0 && !heartbeat.active());
    press(200);
    state("wrong_chip");
    assert(!Wire.writes);
    Wire.drv[0] = 0xE0;
    Wire.drv[12] = 1;
    Wire.stuckGo = true;
    press(200);
    state("busy");
    assert(!Wire.writes);
    Wire.drv[12] = 0;
    Wire.stuckGo = false;
    press(200);
    assert(Wire.drv[6] == 7 && Wire.fires == 1);
    advance(400);
    state("done");
    assert(heartbeat.pairs() == 1 && Wire.drv[1] == 0x40);

    clockMs = 0xFFFFF800;
    press(1500);
    assert(Wire.drv[6] == 8 && Wire.fires == 2);
    for (int i = 0; i < 9; ++i) {
        uint32_t previous = Wire.firedAt;
        advance(857);
        assert(Wire.firedAt - previous == 857);
    }
    advance(1500);
    state("done");
    assert(Wire.fires == 11 && heartbeat.pairs() == 10 && !heartbeat.active());
    for (int slot = 0; slot < 8; ++slot)
        assert(!values[slot].fault && values[slot].millivolts == Wire.millivoltsFor(slot));

    press(1400);
    advance(400);
    state("interval");
    press(150);
    advance(1500);
    assert(!heartbeat.active() && Wire.fires == 12);
    Wire.ignoreStart = true;
    press(200);
    state("start_unconfirmed");
    Wire.ignoreStart = false;
    press(200);
    Wire.drv[1] = 0x40;
    Wire.drv[12] = 0;
    advance(30);
    state("mode_lost");
    assert(!heartbeat.pairs());
    press(200);
    advance(1, false, false);
    state("cancelled");
    advance(1);
    Wire.stuckGo = true;
    press(200);
    advance(800);
    state("timeout");
    assert(Wire.drv[1] == 0x40);
    Wire.stuckGo = false;
    press(200);
    Wire.drv[0] |= 2;
    advance(30);
    state("driver_fault");
    Wire.drv[0] = 0xE0;
    press(200);
    Wire.failNextRead = true;
    advance(30);
    state("i2c");
    press(200);
    Wire.rejectStandby = true;
    advance(400);
    state("stop_unconfirmed");
    Wire.rejectStandby = false;
    press(1500);
    Wire.wedgeNextRead[1] = true;
    advance(100);
    assert(hubRecoveries == 2 && !heartbeat.active());
    int fires = Wire.fires;
    advance(1000);
    assert(Wire.fires == fires);
#endif
}
