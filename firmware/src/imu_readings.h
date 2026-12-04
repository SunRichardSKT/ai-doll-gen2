#pragma once
#include <math.h>
#include "bmi2_defs.h"

namespace Gen2 {
struct ImuReadings {
    bmi2_sens_axes_data acc{}, gyr{};
    uint32_t accelAt = 0, gyroAt = 0;
    bool hasAccel = false, hasGyro = false;

    void update(const bmi2_sens_data& sample, uint32_t now) {
        if (sample.status & BMI2_DRDY_ACC_MASK) {
            acc = sample.acc;
            accelAt = now;
            hasAccel = true;
        }
        if (sample.status & BMI2_DRDY_GYR_MASK) {
            gyr = sample.gyr;
            gyroAt = now;
            hasGyro = true;
        }
    }

    uint32_t age(uint32_t now) const {
        return (now - accelAt > now - gyroAt) ? now - accelAt : now - gyroAt;
    }

    bool valid(uint32_t now) const {
        return hasAccel && hasGyro && age(now) <= 200;
    }

    // Angle between board +Z and measured acceleration, for quasi-static use.
    float inclination() const {
        const float horizontal = hypotf(acc.x, acc.y);
        const float magnitudeG = hypotf(horizontal, acc.z) / 8192.0f; // ±4 g range
        if (magnitudeG < 0.85f || magnitudeG > 1.15f) return NAN;
        return atan2f(horizontal, acc.z) * 57.2957795f;
    }
};
}
