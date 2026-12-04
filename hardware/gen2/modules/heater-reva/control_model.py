# SPDX-License-Identifier: AGPL-3.0-only
"""Executable control-policy reference for the future local heater firmware."""
from dataclasses import dataclass
from math import isfinite


@dataclass(frozen=True)
class Limits:
    max_target_c: float
    trip_c: float
    cooldown_c: float
    max_duty: float
    timeout_ms: int = 1000
    hysteresis_c: float = 0.5

    def __post_init__(self):
        numbers = (self.max_target_c, self.trip_c, self.cooldown_c,
                   self.max_duty, self.hysteresis_c)
        if not all(isfinite(v) for v in numbers):
            raise ValueError("Limits must be finite")
        if not self.cooldown_c < self.max_target_c < self.trip_c:
            raise ValueError("Cooldown, target ceiling and trip must be ordered")
        if not 0 < self.max_duty <= 1 or not 1 <= self.timeout_ms <= 2000 or self.hysteresis_c <= 0:
            raise ValueError("Invalid duty, timeout or hysteresis")


class Heater:
    def __init__(self, limits=None):
        self.limits = limits
        self.target = None
        self.last_command_ms = None
        self.fault = None
        self.duty = 0.0

    def _check_timeout(self, now_ms):
        if self.last_command_ms is not None and self.limits:
            elapsed = ((now_ms & 0xFFFFFFFF) - self.last_command_ms) & 0xFFFFFFFF
            if elapsed >= self.limits.timeout_ms:
                self.fault = "communication_timeout"
                self.duty = 0

    def command(self, now_ms, target_c):
        """Refresh the local watchdog only after a complete validated command."""
        if self.limits is None:
            raise ValueError("Material and actuator limits must be configured")
        if not isfinite(target_c) or target_c > self.limits.max_target_c:
            self.duty = 0
            self.fault = "invalid_command"
            raise ValueError("Target exceeds the configured material limit")
        # A late command must not erase a timeout between control-loop updates.
        self._check_timeout(now_ms)
        self.target = target_c
        self.last_command_ms = now_ms & 0xFFFFFFFF

    def stop(self):
        self.duty = 0
        self.target = None
        self.last_command_ms = None

    def update(self, now_ms, temperature_c, *, sensor_ok=True,
               enable=False, hardware_trip=False):
        """Call from the module loop with the latest validated probe sample."""
        if hardware_trip:
            self.fault = "hardware_trip"
        elif not sensor_ok or not isfinite(temperature_c):
            self.fault = "probe_fault"
        elif self.limits and temperature_c >= self.limits.trip_c:
            self.fault = "overtemperature"
        else:
            self._check_timeout(now_ms)
        if self.fault or self.limits is None or not enable or self.target is None:
            self.duty = 0
        elif temperature_c <= self.target - self.limits.hysteresis_c:
            self.duty = self.limits.max_duty
        elif temperature_c >= self.target:
            self.duty = 0
        return self.duty

    def clear_fault(self, temperature_c, *, sensor_ok, hardware_trip):
        if (self.limits is None or not sensor_ok or hardware_trip
                or not isfinite(temperature_c) or temperature_c > self.limits.cooldown_c):
            return False
        self.fault = None
        self.stop()
        return True
