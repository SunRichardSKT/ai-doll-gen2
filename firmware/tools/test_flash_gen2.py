"""Run with a generated bundle as the first argument. USB is mocked."""

import itertools
import json
from pathlib import Path
import sys
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch
from zipfile import ZipFile

import flash_gen2 as flash


class FlashTest(unittest.TestCase):
    def malformed(self, change):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "modified.zip"
            with ZipFile(bundle) as archive:
                entries = {name: archive.read(name) for name in archive.namelist()}
            manifest = json.loads(entries[flash.MANIFEST])
            change(manifest, entries)
            entries[flash.MANIFEST] = json.dumps(manifest).encode()
            with ZipFile(path, "w") as archive:
                for name, data in entries.items():
                    archive.writestr(name, data)
            with patch.object(flash, "native_port") as port:
                with self.assertRaises(ValueError):
                    flash.write_bundle(path, "test", 1)
                port.assert_not_called()

    def test_actual_bundle(self):
        firmware, images = flash.validate_bundle(bundle)
        self.assertEqual(firmware, flash.application_version(images["firmware.bin"]))
        self.assertEqual(set(images), set(flash.IMAGES))

    def test_reject_wrong_manifest_target(self):
        self.malformed(lambda manifest, _: manifest.update(chip="esp32c3"))

    def test_reject_wrong_manifest_version(self):
        self.malformed(lambda manifest, _: manifest.update(firmware="doll-lab-99.0.0"))

    def test_reject_wrong_chip_inside_image(self):
        def change(manifest, entries):
            image = bytearray(entries["firmware.bin"])
            image[12] = 5
            entries["firmware.bin"] = bytes(image)
            next(row for row in manifest["images"] if row["file"] == "firmware.bin")["sha256"] = flash.sha256(image)
        self.malformed(change)

    def test_reject_bad_sha256(self):
        self.malformed(lambda manifest, _: manifest["images"][0].update(sha256="0" * 64))

    def test_reject_bad_offset(self):
        self.malformed(lambda manifest, _: manifest["images"][0].update(offset="0x1000"))

    def test_reject_image_crossing_partition(self):
        def change(manifest, entries):
            image = b"\xFF" * (0x8000 + 1)
            manifest["images"][0].update(bytes=len(image), sha256=flash.sha256(image))
            entries["bootloader.bin"] = image
        self.malformed(change)

    def test_reject_wrong_hardware_before_write(self):
        for probe in ("Chip is ESP32-C3\nDetected flash size: 16MB\n",
                      "Chip is ESP32-S3 (QFN56)\nDetected flash size: 8MB\n"):
            with self.subTest(probe=probe), patch.object(flash, "esptool", return_value=probe) as esp, \
                    patch.object(flash, "native_port", return_value=SimpleNamespace()):
                with self.assertRaises(ValueError):
                    flash.write_bundle(bundle, "test", 1)
                esp.assert_called_once_with("test", 1, "flash_id")

    def test_each_write_provisions_and_reads_a_new_identity(self):
        first = SimpleNamespace(serial_number="same", location="same")
        identities = []
        firmware, _ = flash.validate_bundle(bundle)

        def usb(_, command, __):
            if command["cmd"] == "flash_identity":
                identities.append((command["flash_id"], "AI-Doll-" + command["suffix"]))
                raise TimeoutError("fixture lost reboot acknowledgement")
            flash_id, device_id = identities[-1] if identities else (None, None)
            return {"firmware": firmware, "hardware": {
                        "chip": flash.TARGET["chip"], "target": flash.TARGET["target"]},
                    "flash_id": flash_id, "device_id": device_id, "configuration_hotspot": device_id}

        replies = itertools.cycle(("Chip is ESP32-S3 (QFN56)\nDetected flash size: 16MB\n",
                                   "Hash of data verified.\n" * 4))
        with patch.object(flash, "native_port", return_value=first), \
                patch.object(flash, "esptool", side_effect=replies) as esp, \
                patch.object(flash, "serial_request", side_effect=usb), patch("builtins.print"):
            flash.write_bundle(bundle, "test", 1)
            flash.write_bundle(bundle, "test", 1)
        self.assertEqual(len(identities), 2)
        self.assertNotEqual(*identities)
        for call in esp.call_args_list[1::2]:
            args = call.args
            self.assertEqual(args[2], "write_flash")
            self.assertEqual(list(args[9::2]), [hex(offset) for offset, _ in flash.IMAGES.values()])


if __name__ == "__main__":
    bundle = Path(sys.argv.pop(1))
    unittest.main()
