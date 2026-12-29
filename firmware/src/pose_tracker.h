// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include "imu_readings.h"

namespace Gen2 {
// Board coordinates only. Yaw about gravity is unobservable with a six-axis IMU.
struct GravityVector {
    int16_t x, y, z;
    float norm() const { return hypotf(hypotf(x, y), z); }
    bool plausible() const { return norm() > 0.88f*8192 && norm() < 1.12f*8192; }
    float angleTo(const GravityVector& other) const {
        const float dot = float(x)*other.x + float(y)*other.y + float(z)*other.z;
        const float cosine = dot/(norm()*other.norm());
        return acosf(fminf(1, fmaxf(-1, cosine))) * 57.2957795f;
    }
};

class PoseTracker {
    GravityVector filtered{}, anchor{};
    uint32_t since = 0, last = 0;
    bool collecting = false;
    uint8_t count = 0;
public:
    void invalidate() { collecting = false; count = 0; }
    bool stable(uint32_t now) const {
        return collecting && count >= 12 && now-last <= 200 && last-since >= 600;
    }
    GravityVector gravity() const { return filtered; }
    const char* orientation() const {
        const float limit = 0.80f * filtered.norm();
        if (fabsf(filtered.z) > limit) return filtered.z > 0 ? "+Z" : "-Z";
        if (fabsf(filtered.x) > limit) return filtered.x > 0 ? "+X" : "-X";
        if (fabsf(filtered.y) > limit) return filtered.y > 0 ? "+Y" : "-Y";
        return "oblique";
    }
    void update(const ImuReadings& imu, uint32_t now) {
        if (!imu.valid(now)) { invalidate(); return; }
        const GravityVector current{imu.acc.x, imu.acc.y, imu.acc.z};
        const float speed = hypotf(hypotf(imu.gyr.x, imu.gyr.y), imu.gyr.z) * (500.0f/32768);
        if (!current.plausible() || speed > 8.0f) { invalidate(); return; }
        if (collecting && now == last) return;
        if (!collecting || now-last > 200 || current.angleTo(anchor) > 5.0f) {
            collecting = true;
            count = 1;
            anchor = filtered = current;
            since = now;
        } else {
            if (count < 16) ++count;
            filtered.x += (current.x - filtered.x) / count;
            filtered.y += (current.y - filtered.y) / count;
            filtered.z += (current.z - filtered.z) / count;
        }
        last = now;
    }
};
}
