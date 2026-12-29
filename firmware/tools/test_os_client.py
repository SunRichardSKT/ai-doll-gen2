# SPDX-License-Identifier: AGPL-3.0-only
"""Loopback fixture. Never connects to a physical device or model."""
import json
import os
from pathlib import Path
import subprocess
import sys
import threading
import unittest
from http.server import BaseHTTPRequestHandler, HTTPServer


class BridgeTest(unittest.TestCase):
    def test_poll_decide_close(self):
        jobs = []
        pending = {"id": "boot-42", "current": {"source": "virtual", "label": "拥抱"}}
        decision = dict(mood=2, level=60, minutes=12, beat=False)

        class Handler(BaseHTTPRequestHandler):
            def log_message(self, *args):
                pass

            def do_POST(self):
                body = json.loads(self.rfile.read(int(self.headers["Content-Length"])))
                jobs.append((self.path, self.headers["Authorization"], body))
                data = {"session": "lease", "pending": pending if body["op"] in ("open", "poll") else None}
                self.send_response(200)
                self.end_headers()
                self.wfile.write(json.dumps(data).encode())

        with HTTPServer(("127.0.0.1", 0), Handler) as server:
            thread = threading.Thread(target=server.serve_forever, daemon=True)
            thread.start()
            try:
                command = [sys.executable, str(Path(__file__).with_name("os_client.py")),
                           f"http://127.0.0.1:{server.server_port}"]
                stdin = "".join(json.dumps(dict(id=k, decision=decision)) + "\n" for k in ["old", "boot-42", "boot-42"])
                result = subprocess.run(command, input=stdin, capture_output=True, encoding="utf-8",
                                        timeout=10, env={**os.environ, "DOLL_OS_CLIENT_KEY": "fixture"}, check=True)
            finally:
                server.shutdown()
                thread.join()
        self.assertEqual(json.loads(result.stdout), pending)
        self.assertNotIn("fixture", result.stderr + result.stdout)
        for url, auth, obj in jobs:
            self.assertEqual(url, "/api/os/ai")
            self.assertEqual(auth, "Bearer fixture")
            if obj["op"] != "open":
                self.assertEqual(obj["session"], "lease")
        self.assertEqual([obj["op"] for _, _, obj in jobs], ["open", "decide", "close"])
        self.assertEqual(jobs[1][2]["decision"], decision)


if __name__ == "__main__":
    unittest.main()
