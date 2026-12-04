// Host-side peripheral models used by test_core_sampling.py.
#include <array>
#include <cassert>
#include <cstdint>
#include <cstring>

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
            assert(written == 1 && bytes[0] == 0);
        }
        return 0;
    }
    size_t requestFrom(uint8_t address, size_t length, bool stop) {
        assert(address == target && length == 2 && stop);
        const int bank = selectedBank();
        assert(millis() - started[bank] >= 3);
        if (wedgeNextRead[bank]) {
            wedgeNextRead[bank] = false;
            wedged = true;
            present[bank] = false;
            return 0;
        }
        const int counts = millivoltsFor(bank * 4 + input[bank]) * 8;
        bytes[0] = counts >> 8;
        bytes[1] = counts & 0xff;
        readAt = 0;
        return 2;
    }
    int read() { assert(readAt < 2); return bytes[readAt++]; }
    static int millivoltsFor(int slot) { return 2300 - 180 * slot; }

private:
    uint8_t target = 0;
    size_t written = 0, readAt = 0;
    std::array<uint8_t, 3> bytes{};
    std::array<int, 2> input{};
    std::array<uint32_t, 2> started{};

    int selectedBank() const {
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
#include "pressure_driver.inc"

void advance(uint32_t duration) {
    for (uint32_t i = 0; i < duration; ++i) {
        clockMs++;
        tickPressure(0xff, clockMs);
        assert(Wire.selected == 0);
    }
}

int main() {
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
}
