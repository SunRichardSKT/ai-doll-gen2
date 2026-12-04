# SPDX-License-Identifier: AGPL-3.0-only
import unittest

from control_model import Heater, Limits


class ControlTests(unittest.TestCase):
    def ready(self, now=0):
        # Synthetic thresholds for software tests, independent of product limits.
        h = Heater(Limits(20, 25, 15, 0.4))
        h.command(now, 18)
        return h

    def test_unconfigured_output_is_off(self):
        self.assertEqual(Heater().update(0, 10, enable=True), 0)

    def test_enable_and_hysteresis(self):
        h = self.ready()
        self.assertEqual(h.update(1, 10, enable=False), 0)
        self.assertEqual(h.update(2, 17, enable=True), 0.4)
        self.assertEqual(h.update(3, 17.8, enable=True), 0.4)
        self.assertEqual(h.update(4, 18, enable=True), 0)

    def test_timeout_latches(self):
        h = self.ready()
        self.assertEqual(h.update(1000, 10, enable=True), 0)
        h.command(1001, 18)
        self.assertEqual(h.update(1002, 10, enable=True), 0)
        self.assertEqual(h.fault, "communication_timeout")

    def test_late_command_cannot_hide_timeout(self):
        h = self.ready()
        self.assertEqual(h.update(1, 10, enable=True), 0.4)
        h.command(1000, 18)
        self.assertEqual(h.duty, 0)
        self.assertEqual(h.fault, "communication_timeout")
        self.assertEqual(h.update(1001, 10, enable=True), 0)

    def test_probe_failure(self):
        for value, valid in ((10, False), (float("nan"), True)):
            h = self.ready()
            self.assertEqual(h.update(1, value, sensor_ok=valid, enable=True), 0)
            self.assertEqual(h.fault, "probe_fault")

    def test_hardware_trip(self):
        h = self.ready()
        self.assertEqual(h.update(1, 10, hardware_trip=True, enable=True), 0)
        self.assertFalse(h.clear_fault(10, sensor_ok=True, hardware_trip=True))

    def test_overtemperature_and_manual_reset(self):
        h = self.ready()
        self.assertEqual(h.update(1, 25, enable=True), 0)
        self.assertFalse(h.clear_fault(19, sensor_ok=True, hardware_trip=False))
        self.assertTrue(h.clear_fault(14, sensor_ok=True, hardware_trip=False))
        self.assertEqual(h.update(2, 10, enable=True), 0)

    def test_counter_wrap(self):
        h = self.ready(0xFFFFFF00)
        self.assertEqual(h.update(0x100, 10, enable=True), 0.4)
        self.assertEqual(h.update(0x300, 10, enable=True), 0)

    def test_bad_command_disables_output(self):
        h = self.ready()
        h.update(1, 10, enable=True)
        with self.assertRaises(ValueError):
            h.command(2, 30)
        self.assertEqual(h.update(3, 10, enable=True), 0)


if __name__ == "__main__":
    unittest.main()
