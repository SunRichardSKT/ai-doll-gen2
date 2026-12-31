# SPDX-License-Identifier: AGPL-3.0-only
"""SDK test with a simulated device. Does not open network connections."""
import json
import unittest

import httpx
from check_device import check, device_url


class Deployment(unittest.IsolatedAsyncioTestCase):
    async def test_read_only(self):
        seen = []

        def respond(request):
            self.assertEqual(request.headers["authorization"], "Bearer simulated")
            self.assertEqual(request.method, "POST")
            rpc = json.loads(request.content)
            op = rpc["method"]
            seen.append(op)
            if op == "notifications/initialized":
                return httpx.Response(202)
            if op == "initialize":
                result = {"protocolVersion": "2025-11-25", "capabilities": {"tools": {}},
                          "serverInfo": {"name": "ai-doll-esp32s3", "version": "simulated"}}
            elif op == "tools/list":
                result = {"tools": [{"name": name, "inputSchema": {"type": "object"}}
                                    for name in ("get_gen2_live", "doll_get_status")]}
            else:
                self.assertEqual(op, "tools/call")
                self.assertEqual(rpc["params"]["name"], "doll_get_status")
                status = {"hardware": {"generation": 2, "carrier": "RevE"},
                          "firmware": "simulated", "ssid": "private"}
                result = {"content": [{"type": "text", "text": json.dumps(status)}]}
            return httpx.Response(200, json={"jsonrpc": "2.0", "id": rpc["id"], "result": result})

        result = await check(device_url("192.168.1.42"), "simulated",
                             transport=httpx.MockTransport(respond))
        self.assertEqual(result, {"firmware": "simulated", "carrier": "RevE",
                                  "protocol": "2025-11-25", "tools": 2})
        self.assertEqual(seen, ["initialize", "notifications/initialized", "tools/list", "tools/call"])

    def test_address(self):
        for address in ["8.8.8.8", "192.168.1.1:80/other", "localhost"]:
            with self.assertRaises(ValueError):
                device_url(address)


if __name__ == "__main__":
    unittest.main()
