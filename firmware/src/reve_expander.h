// SPDX-License-Identifier: AGPL-3.0-only
#pragma once

#include <stdint.h>

namespace Gen2 {
// RevE U17 (TCA9534 at 0x20 on the internal bus). IO owns the bus and address.
// J11 P0..P5 have no internal pull-ups. Unconnected levels are not presence flags.
template<class IO>
class RevEExpander {
public:
    void tick(uint32_t now) {
        if (attempted_ && now - attemptedAt_ < (ok_ ? 100U : 1000U)) return;
        attempted_ = true;
        attemptedAt_ = now;
        ok_ = sample();
        if (!ok_) ++errors_;
    }

    bool valid(uint32_t now) const { return ok_ && now - attemptedAt_ <= 300U; }
    uint8_t inputs() const { return inputs_; } // Last good levels. Check valid() first.
    uint32_t errors() const { return errors_; }

private:
    // TI SCPS197D section 8.6.3. A one in Configuration selects an input.
    static constexpr uint8_t Input = 0, Output = 1, Invert = 2, Config = 3;
    static constexpr uint8_t J11 = 0x3F, ResetGates = 0xC0;
    bool attempted_ = false, ok_ = false;
    uint32_t attemptedAt_ = 0, errors_ = 0;
    uint8_t inputs_ = 0;

    bool sample() {
        uint8_t directions, latch, inversion, pins;
        if (!IO::read(Config, directions) || !IO::read(Output, latch)) return false;
        // Q3/Q4 assert RESET_N when their gate is high. POR sets the latch
        // to 0xff. Clear and verify it BEFORE enabling either output driver.
        if (latch & ResetGates) {
            if (!IO::write(Output, latch & J11) || !IO::read(Output, latch)
                || (latch & ResetGates)) return false;
        }
        if (directions != J11 && !IO::write(Config, J11)) return false;

        if (!IO::read(Invert, inversion) || !IO::read(Input, pins)) return false;
        // Reject a sample taken during a peripheral reset. Next poll restores
        // the configuration even if the MCU never lost power.
        if (!IO::read(Config, directions) || directions != J11) return false;
        inputs_ = (pins ^ inversion) & J11;
        return true;
    }
};
} // namespace Gen2
