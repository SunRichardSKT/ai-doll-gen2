// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <stdint.h>
#include <string.h>

namespace Gen2 {
// RevB port B only. The DRV2605L plays one finite sequence at a time.
// IO supplies read(reg, byte&) and write(reg, byte) on the shared bus.
template<class IO>
class HeartbeatBench {
    enum : uint8_t { Status = 0x00, Mode = 0x01, Library = 0x03, Sequence = 0x04,
                     Go = 0x0C, Clamp = 0x17, Feedback = 0x1A, Control3 = 0x1D };
    enum : uint32_t { PeriodMs = 857, PollMs = 20, TimeoutMs = 750 };
    bool released = false, held = false, playing = false;
    uint32_t pressedAt = 0, startedAt = 0, polledAt = 0;
    uint8_t goal = 0, completed = 0;
    uint8_t effect = 7;
    const char* result = "idle";

    bool healthy() {
        uint8_t status;
        if (!IO::read(Status, status)) { result = "i2c"; return false; }
        if ((status >> 5) != 7) {
            // Do not send even a standby command to an unrecognized device.
            goal = 0;
            playing = false;
            result = "wrong_chip";
            return false;
        }
        if (status & 0x0B) { result = "driver_fault"; return false; }
        return true;
    }

    void finish(const char* reason) {
        result = reason;
        // A failed write cannot be treated as confirmation that the motor stopped.
        if (!IO::write(Mode, 0x40)) result = "stop_unconfirmed";
        playing = false;
        goal = 0;
    }

    void trigger(uint32_t now) {
        if (!healthy()) { goal = 0; return; }
        uint8_t go, feedback, control;
        if (!IO::read(Go, go) || !IO::read(Feedback, feedback) || !IO::read(Control3, control)) {
            goal = 0;
            result = "i2c";
            return;
        }
        if (go & 1) { goal = 0; result = "busy"; return; }
        // ERM, open loop, ~2.98 V full scale. Reconfigure on every pair in
        // case the independently powered board lost its register contents.
        if (!IO::write(Mode, 0) || !IO::write(Feedback, feedback & 0x7F) ||
            !IO::write(Control3, control | 0x20) || !IO::write(Clamp, 0x8A) ||
            !IO::write(Library, 3) || !IO::write(Sequence, effect) ||
            !IO::write(Sequence + 1, 0x8F) || !IO::write(Sequence + 2, goal == 1 ? effect : 8) ||
            !IO::write(Sequence + 3, 0) || !IO::write(Go, 1)) {
            finish("i2c");
            return;
        }
        if (!IO::read(Go, go) || !(go & 1)) {
            finish("start_unconfirmed");
            return;
        }
        startedAt = polledAt = now;
        playing = true;
        result = "playing";
    }

public:
    bool active() const { return goal != 0; }
    uint8_t pairs() const { return completed; }
    const char* state() const { return result; }

    bool probe() {
        if (active() || !healthy()) return false;
        uint8_t go;
        if (!IO::read(Go,go)) { result="i2c"; return false; }
        if (go & 1) { result="busy"; return false; }
        finish("ready");
        return !strcmp(result,"ready");
    }
    bool pair(uint32_t now,bool soft) {
        if (active()) return false;
        goal=1; completed=0; effect=soft?8:7;
        trigger(now);
        return active();
    }

    void cancel(const char* reason = "cancelled") {
        released = held = false;
        if (active()) finish(reason);
    }

    void tick(uint32_t now, bool down, bool allowed) {
        if (!allowed) { cancel(); return; }
        if (!active()) {
            // Never interpret an already held button (boot, OTA, reset) as a request.
            if (!released) { released = !down; return; }
            if (down && !held) { held = true; pressedAt = now; }
            if (down || !held) return;
            held = false;
            const uint32_t duration = now - pressedAt;
            if (duration >= 60 && duration < 600) goal = 1;
            else if (duration >= 1000 && duration < 2000) goal = 10;
            else return; // Leave the existing 3 s setup gesture alone.
            completed = 0; effect=7;
            trigger(now);
            return;
        }
        if (down && (completed || now - startedAt >= 25)) {
            cancel();
            return;
        }
        if (playing) {
            if (now - polledAt < PollMs) return;
            polledAt = now;
            uint8_t go;
            if (!IO::read(Go, go)) { finish("i2c"); return; }
            if (!healthy()) {
                if (active()) finish(result);
                return;
            }
            if (go & 1) {
                if (now - startedAt >= TimeoutMs) finish("timeout");
                return;
            }
            // A brownout also clears GO, but returns MODE to standby.
            uint8_t mode;
            if (!IO::read(Mode, mode) || (mode & 0xC7)) { finish("mode_lost"); return; }
            playing = false;
            if (++completed == goal) { finish("done"); return; }
            result = "interval";
        }
        if (now - startedAt >= PeriodMs) trigger(now);
    }
};
}
