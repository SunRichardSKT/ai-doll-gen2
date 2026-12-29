// SPDX-License-Identifier: AGPL-3.0-only
#include <cassert>
#include <cstdio>
#include "reve_expander.h"

struct Model {
    uint8_t pins = 0x25, output = 0xFF, invert = 0, config = 0xFF;
    int transactions = 0, writes = 0, nack = 0;
    bool ignoreLatch = false, ignoreConfig = false, resetOnSample = false;
    void powerCycle() { output = config = 0xFF; invert = 0; }
};
static Model chip;

struct Bus {
    static bool read(uint8_t reg, uint8_t& value) {
        if (++chip.transactions == chip.nack) return false;
        switch (reg) {
            case 0:
                value = ((chip.pins ^ chip.invert) & chip.config)
                      | (chip.output & ~chip.config);
                if (chip.resetOnSample) chip.powerCycle();
                break;
            case 1: value = chip.output; break;
            case 2: value = chip.invert; break;
            case 3: value = chip.config; break;
            default: assert(false);
        }
        return true;
    }
    static bool write(uint8_t reg, uint8_t value) {
        if (++chip.transactions == chip.nack) return false;
        ++chip.writes;
        if (reg == 1) {
            assert(value == (chip.output & 0x3F)); // Preserve J11 latches.
            if (!chip.ignoreLatch) chip.output = value;
        } else {
            assert(reg == 3 && value == 0x3F);
            assert((chip.output & 0xC0) == 0);
            if (!chip.ignoreConfig) chip.config = value;
        }
        // No intermediate state may drive either reset gate high.
        assert(!(chip.output & ~chip.config & 0xC0));
        return true;
    }
};
using Driver = Gen2::RevEExpander<Bus>;

int main() {
    Driver device;
    assert(!device.valid(0));
    device.tick(0);
    assert(device.valid(0) && device.inputs() == 0x25 && !device.errors());
    assert(chip.output == 0x3F && chip.config == 0x3F && chip.writes == 2);
    const int startup = chip.transactions;
    chip.pins = 0xD2;
    device.tick(99);
    assert(chip.transactions == startup);
    device.tick(100);
    assert(device.inputs() == 0x12 && chip.writes == 2);
    assert(device.valid(400) && !device.valid(401));

    // A reset of U17 alone must trigger a fresh latch-before-direction sequence.
    chip.powerCycle();
    device.tick(500);
    assert(device.valid(500) && chip.writes == 4);
    chip.resetOnSample = true;
    device.tick(600);
    assert(!device.valid(600) && device.errors() == 1);
    chip.resetOnSample = false;
    device.tick(1600);
    assert(device.valid(1600) && chip.writes == 6);

    // The MCU may reboot while U17 retains an older configuration.
    chip.output = 0xC7;
    chip.config = 0xC0;
    chip.invert = 0x16;
    device.tick(1700);
    assert(device.valid(1700) && device.inputs() == 0x12);
    assert(chip.output == 7 && chip.config == 0x3F && chip.invert == 0x16);

    // Interrupt each initialization transaction and recover across millis wrap.
    constexpr uint32_t start = UINT32_MAX - 199U;
    for (int step = 1; step <= startup; ++step) {
        chip = Model{};
        chip.nack = step;
        Driver d;
        d.tick(start);
        assert(!d.valid(start) && d.errors() == 1);
        d.tick(start + 999U);
        assert(chip.transactions == step);
        d.tick(start + 1000U);
        assert(d.valid(start + 1000U) && d.inputs() == 0x25 && d.errors() == 1);
    }
    chip = Model{};
    chip.ignoreLatch = true;
    Driver stuck;
    stuck.tick(0);
    assert(!stuck.valid(0) && chip.config == 0xFF && chip.writes == 1);
    chip.ignoreLatch = false;
    chip.ignoreConfig = true;
    stuck.tick(1000);
    assert(!stuck.valid(1000) && stuck.errors() == 2);
    chip.ignoreConfig = false;
    stuck.tick(2000);
    assert(stuck.valid(2000) && stuck.errors() == 2);
    chip.nack = chip.transactions + 1;
    stuck.tick(2100);
    assert(!stuck.valid(2100) && stuck.errors() == 3);
    std::puts("PASS RevE U17: J11, reset ordering, POR recovery, bus errors and wraparound");
}
