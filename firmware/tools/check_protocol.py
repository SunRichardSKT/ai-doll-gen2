"""Compare the Gen2 wire contract with an existing Gen1 firmware checkout."""
import argparse
import importlib.util
import json
from pathlib import Path
import re


UNCHANGED_PROTOCOL = (
    "archive_lease.h", "device_discovery.h", "event_integrity.h", "event_storage.h",
    "remote_uplink.h", "setup_page.h", "channel_rpc.h",
)


def catalog(root):
    tools = json.loads((root / "device_tools.json").read_text(encoding="utf-8"))
    by_name = {item["name"]: item["inputSchema"] for item in tools}
    assert len(by_name) == len(tools), "Duplicate tool names"
    return by_name


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("gen1_source", type=Path, help="Path to Gen1 firmware/src")
    args = cli.parse_args()
    old = args.gen1_source
    new = Path(__file__).resolve().parents[1] / "src"
    old_tools, new_tools = catalog(old), catalog(new)
    for name, schema in old_tools.items():
        assert new_tools.get(name) == schema, f"Legacy MCP schema changed for {name}"

    gen1 = (old / "lab_main.cpp").read_text(encoding="utf-8")
    gen2 = (new / "main.cpp").read_text(encoding="utf-8")
    protocol = lambda text: re.search(r'PROTOCOL="([^"]+)"', text).group(1)
    assert protocol(gen1) == protocol(gen2)
    routes = lambda text: set(re.findall(r'web\.on\("([^"]+)",(HTTP_\w+)', text))
    assert routes(gen1) <= routes(gen2), "An HTTP route was dropped"

    for filename in UNCHANGED_PROTOCOL:
        assert (old / filename).read_bytes() == (new / filename).read_bytes(), filename
    # Event field contracts shared with deployed clients.
    for helper in ("encodeTouchRecord", "touchRead"):
        bodies = [text.split(f"static void {helper}(", 1)[1].split("\n}\n", 1)[0]
                  for text in ((old / "touch_events.h").read_text(encoding="utf-8"),
                               (new / "touch_events.h").read_text(encoding="utf-8"))]
        assert bodies[0] == bodies[1], f"Legacy event serialization changed in {helper}"
    discovery_path = old.resolve().parents[1] / "tools/device_discovery.py"
    spec = importlib.util.spec_from_file_location("gen1_discovery", discovery_path)
    discovery = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(discovery)
    version = re.search(r'VERSION="([^"]+)"', gen2).group(1)
    nonce, device, token = "c" * 24, "AI-Doll-001abc", "fixture-token-not-a-device-key"
    reply = dict(protocol=discovery.PROTOCOL, nonce=nonce, device_id=device, port=80, firmware=version,
                 proof=discovery.signature(token, nonce, device, version))
    assert discovery.verify_reply(json.dumps(reply), ("10.20.0.10", 28768), nonce, device, token)
    print("Gen1 discovery accepts the Gen2 firmware identifier and signed reply")
    print(f"MCP {protocol(gen2)}, {len(old_tools)} existing tool schemas and {len(routes(gen1))} HTTP routes match")


if __name__ == "__main__":
    main()
