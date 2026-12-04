"""Build, validate and flash an AI Doll Gen2 USB bundle."""

import argparse
from datetime import datetime, timezone
import hashlib
import json
from pathlib import Path
import re
import struct
import subprocess
import sys
import tempfile
import time
import uuid
import zipfile


TARGET = {"target": "ai-doll-gen2-reva", "chip": "esp32s3", "flashSize": "16MB",
          "flashMode": "dio", "flashFrequency": "80m"}
VERSION_MARKER = re.compile(rb"doll-lab-[0-9]+\.[0-9]+\.[0-9]+\x00")
IMAGES = {
    "bootloader.bin": (0, 0x8000),
    "partitions.bin": (0x8000, 0x9000),
    "boot_app0.bin": (0xE000, 0x10000),
    "firmware.bin": (0x10000, 0x650000),
}
PARTITIONS = [
    (1, 2, 0x9000, 0x5000, b"nvs"),
    (1, 0, 0xE000, 0x2000, b"otadata"),
    (0, 0x10, 0x10000, 0x640000, b"app0"),
    (0, 0x11, 0x650000, 0x640000, b"app1"),
    (1, 0x82, 0xC90000, 0x360000, b"spiffs"),
    (1, 3, 0xFF0000, 0x10000, b"coredump"),
]
MANIFEST = "FLASH_MANIFEST.json"
INSTALLER = Path(__file__).name
REQUIREMENTS = "requirements-flash.txt"
LICENSES = {
    "LICENSE": "LICENSE",
    "licenses/Bosch-BSD-3-Clause.txt": "lib/BoschBMI270/LICENSE",
    "licenses/QR-Code-MIT.txt": "clients/operit/vendor/qrcodegen.LICENSE",
    "licenses/rJSmin-Apache-2.0.txt": "tools/vendor/rjsmin.LICENSE",
}


def sha256(data):
    return hashlib.sha256(data).hexdigest()


def application_version(data):
    versions = set(VERSION_MARKER.findall(data))
    if len(versions) != 1 or b"ai-doll-esp32s3\0" not in data:
        raise ValueError("The application is missing a unique Gen2 version")
    return versions.pop()[:-1].decode("ascii")


def validate_image(name, data, firmware):
    if name in ("bootloader.bin", "firmware.bin"):
        if (len(data) < 24 or data[0] != 0xE9 or data[2:4] != b"\x02\x4f" or
                int.from_bytes(data[12:14], "little") != 9):
            raise ValueError(f"{name} is not an ESP32-S3 / 16MB / DIO / 80MHz image")
        if name == "firmware.bin" and application_version(data) != firmware:
            raise ValueError("The application version does not match the manifest")
    elif name == "partitions.bin":
        position = 32 * len(PARTITIONS)
        if len(data) != 0xC00 or data[position:position + 2] != b"\xeb\xeb" or (
            hashlib.md5(data[:position], usedforsecurity=False).digest() != data[position + 16:position + 32]
        ) or any(byte != 0xFF for byte in data[position + 32:]):
            raise ValueError("Invalid ESP32-S3 partition table")
        for index, expected in enumerate(PARTITIONS):
            magic, kind, subtype, address, length, label, flags = struct.unpack_from("<HBBII16sI", data, 32 * index)
            if (magic != 0x50AA or flags or
                    (kind, subtype, address, length, label.rstrip(b"\0")) != expected):
                raise ValueError("Partition map differs from Gen2")
    elif len(data) != 0x2000:
        raise ValueError("boot_app0.bin must fill the 8 KiB OTA selection partition")


def validate_bundle(path):
    with zipfile.ZipFile(path) as archive:
        entries = archive.infolist()
        required = set(IMAGES) | set(LICENSES) | {MANIFEST, INSTALLER, REQUIREMENTS, "README.txt"}
        if len(entries) != len(required) or {entry.filename for entry in entries} != required:
            raise ValueError("Bundle must contain the four images, manifest and flasher at its root")
        if archive.getinfo(MANIFEST).file_size > 16384:
            raise ValueError("Manifest exceeds 16 KiB")
        manifest = json.loads(archive.read(MANIFEST))
        if not isinstance(manifest, dict) or any(manifest.get(key) != value for key, value in TARGET.items()):
            raise ValueError("Manifest does not target Gen2")
        firmware = manifest.get("firmware")
        rows = manifest.get("images")
        if not isinstance(rows, list) or len(rows) != len(IMAGES) or any(
            not isinstance(row, dict) or not isinstance(row.get("file"), str) for row in rows
        ) or {row["file"] for row in rows} != set(IMAGES):
            raise ValueError("Manifest must describe each required image exactly once")
        result = {}
        for row in rows:
            name = row["file"]
            offset, limit = IMAGES[name]
            size = archive.getinfo(name).file_size
            if row.get("offset") != hex(offset) or not 0 < size <= limit - offset or row.get("bytes") != size:
                raise ValueError(f"Invalid image address or size: {name}")
            data = archive.read(name)
            if sha256(data) != row.get("sha256"):
                raise ValueError(f"SHA-256 mismatch: {name}")
            validate_image(name, data, firmware)
            result[name] = data
    return firmware, result


def build_bundle(build, boot_app0, output):
    paths = {name: boot_app0 if name == "boot_app0.bin" else build / name for name in IMAGES}
    images = {name: path.read_bytes() for name, path in paths.items()}
    firmware = application_version(images["firmware.bin"])
    manifest = {**TARGET, "firmware": firmware, "images": [
        {"file": name, "offset": hex(IMAGES[name][0]), "bytes": len(data), "sha256": sha256(data)}
        for name, data in images.items()
    ]}
    with tempfile.TemporaryDirectory(dir=output.parent) as temp:
        bundle = Path(temp) / output.name
        with zipfile.ZipFile(bundle, "w", compression=zipfile.ZIP_DEFLATED) as archive:
            for name, data in images.items():
                archive.writestr(name, data)
            archive.writestr(MANIFEST, json.dumps(manifest, indent=2) + "\n")
            script = Path(__file__).resolve()
            archive.write(script, INSTALLER)
            archive.write(script.with_name(REQUIREMENTS), REQUIREMENTS)
            for target, source in LICENSES.items():
                archive.write(script.parents[1] / source, target)
            archive.writestr("README.txt", f"AI Doll Gen2 {firmware}\n"
                             "python -m pip install -r requirements-flash.txt\n"
                             "python flash_gen2.py check <bundle.zip>\n"
                             "python flash_gen2.py write <bundle.zip> --port <ESP32-S3 native USB port>\n"
                             "Use only the DevKitC-1 ESP32-S3 native USB port. Disconnect external 5V and remove JP1 for USB maintenance.\n"
                             "Corresponding source: https://github.com/SunRichardSKT/ai-doll-gen2\n")
        validate_bundle(bundle)
        if output.exists():
            raise ValueError(f"Output exists: {output}")
        bundle.replace(output)
    print(f"{sha256(output.read_bytes())}  {output.name}")


def require_s3_flash(output):
    if not re.search(r"^Chip is ESP32-S3(?:\s|$)", output, re.MULTILINE):
        raise ValueError("The bootloader did not identify itself as ESP32-S3")
    if not re.search(r"^Detected flash size: 16MB\s*$", output, re.MULTILINE):
        raise ValueError("The bootloader did not report 16MB Flash")


def esptool(port, timeout, *arguments):
    cmd = [sys.executable, "-m", "esptool", "--chip", "esp32s3", "--port", port, *arguments]
    result = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                            encoding="utf-8", errors="replace", timeout=timeout)
    print(result.stdout, end="", flush=True)
    if result.returncode:
        raise RuntimeError(f"esptool exited with code {result.returncode}")
    return result.stdout


def native_port(port):
    from serial.tools.list_ports import comports

    return next((entry for entry in comports() if entry.device.casefold() == port.casefold() and
                 (entry.vid, entry.pid) == (0x303A, 0x1001)), None)


def serial_request(port, message, timeout):
    import serial

    ident = uuid.uuid4().hex
    packet = json.dumps(dict(message, serial_request_id=ident)).encode()
    if (len(packet) + 1) % 64 == 0:
        packet += b" "
    with serial.Serial(port=None, baudrate=115200, timeout=0.2, write_timeout=2) as link:
        link.dtr = link.rts = False
        link.port = port
        link.open()
        link.write(packet + b"\n")
        link.flush()
        deadline = time.monotonic() + timeout
        buffered = b""
        while time.monotonic() < deadline:
            buffered += link.read_until(b"\n", size=16384)
            if not buffered.endswith(b"\n"):
                if len(buffered) >= 16384:
                    buffered = b""
                continue
            try:
                result = json.loads(buffered)
            except (UnicodeDecodeError, ValueError):
                result = None
            buffered = b""
            if isinstance(result, dict) and result.get("serial_request_id") == ident:
                return result
    raise TimeoutError("No matching USB firmware reply")


def same_unit(port, first):
    current = native_port(port)
    return current and (not first.serial_number or first.serial_number == current.serial_number) and (
        not first.location or first.location == current.location
    )


def read_status(port, first, timeout, firmware, flash_id=None, device_id=None):
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        try:
            if same_unit(port, first):
                state = serial_request(port, {"cmd": "status"}, min(2, max(0, deadline - time.monotonic())))
                hardware = state.get("hardware") or {}
                if (state.get("firmware"), hardware.get("chip"), hardware.get("target")) != (
                    firmware, TARGET["chip"], TARGET["target"]
                ):
                    raise ValueError("USB application reports a different target or version")
                if not flash_id or (state.get("flash_id") == flash_id and state.get("device_id") == device_id):
                    return state
        except (OSError, TimeoutError):
            pass
        time.sleep(0.25)
    raise TimeoutError("Gen2 status did not return on the selected USB port")


def write_bundle(path, port, timeout):
    firmware, images = validate_bundle(path)
    first = native_port(port)
    if not first:
        raise ValueError("Choose the DevKitC-1 native ESP32-S3 USB serial port (303a:1001)")
    with tempfile.TemporaryDirectory() as temp:
        pairs = []
        for name, (offset, _) in IMAGES.items():
            image = Path(temp) / name
            image.write_bytes(images[name])
            pairs.extend([hex(offset), str(image)])
        require_s3_flash(esptool(port, timeout, "flash_id"))
        if not same_unit(port, first):
            raise RuntimeError("Selected device changed after probe")
        print("Writing Gen2 USB images; keep the same board connected.", flush=True)
        output = esptool(port, max(timeout, 180), "write_flash", "--flash_mode", "dio", "--flash_freq", "80m",
                         "--flash_size", "16MB", *pairs)
        if output.count("Hash of data verified.") != len(IMAGES):
            raise RuntimeError("The writer did not confirm all four image hashes")
    read_status(port, first, timeout, firmware)
    suffix = uuid.uuid4().hex[:20]
    flash_id = datetime.now(timezone.utc).strftime("%Y%m%d-%H%M%S-") + suffix
    device_id = "AI-Doll-" + suffix
    print(f"Provisioning {device_id} ({flash_id})", flush=True)
    if not same_unit(port, first):
        raise RuntimeError("Selected device changed before provisioning")
    try:
        reply = serial_request(port, {"cmd": "flash_identity", "suffix": suffix, "flash_id": flash_id}, 4)
    except (OSError, TimeoutError):
        # A valid request can reboot before its reply reaches the host.
        reply = None
    if reply is not None and (reply.get("ok") is not True or reply.get("device_id") != device_id):
        raise RuntimeError("The firmware did not confirm the new identity")
    state = read_status(port, first, timeout, firmware, flash_id, device_id)
    if state.get("configuration_hotspot") != device_id:
        raise RuntimeError("Provisioned hotspot name did not match the device identity")
    print(json.dumps({"device_id": device_id, "flash_id": flash_id, "port": port,
                      "firmware": state["firmware"], "hotspot": device_id}, ensure_ascii=False))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest="action", required=True)
    build = commands.add_parser("pack")
    build.add_argument("build_dir", type=Path)
    build.add_argument("boot_app0", type=Path)
    build.add_argument("output", type=Path)
    check = commands.add_parser("check", help="Validate the bundle without accessing USB")
    check.add_argument("bundle", type=Path)
    write = commands.add_parser("write")
    write.add_argument("bundle", type=Path)
    write.add_argument("--port", required=True)
    write.add_argument("--timeout", type=int, choices=range(10, 181), metavar="10-180", default=60)
    args = parser.parse_args()
    try:
        if args.action == "pack":
            build_bundle(args.build_dir, args.boot_app0, args.output)
        elif args.action == "check":
            firmware, images = validate_bundle(args.bundle)
            print(f"Checked {TARGET['target']} / {firmware}: {len(images)} images, no USB access")
        else:
            write_bundle(args.bundle, args.port, args.timeout)
    except (OSError, ValueError, RuntimeError, zipfile.BadZipFile, subprocess.TimeoutExpired) as error:
        sys.exit(f"Gen2: {error}")


if __name__ == "__main__":
    main()
