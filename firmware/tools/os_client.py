# SPDX-License-Identifier: AGPL-3.0-only
"""External AI bridge. One JSON job per stdout line, one decision per stdin line."""
import argparse
import getpass
import http.client
import json
import os
from queue import Empty, Queue
import sys
import threading
from urllib.parse import urlsplit


class Client:
    def __init__(self, origin, key):
        u = urlsplit(origin)
        if u.scheme != "http" or not u.hostname or u.username or u.password or u.path not in ("", "/") or u.query or u.fragment:
            raise ValueError("Use the local board origin, such as http://ai-doll-xxxxxx.local")
        self.host, self.port, self.key = u.hostname, u.port, key
        self.session = ""

    def call(self, op, **fields):
        body = json.dumps(dict(op=op, session=self.session, **fields)).encode()
        conn = http.client.HTTPConnection(self.host, self.port or 80, timeout=4)
        try:
            conn.request("POST", "/api/os/ai", body, {"Content-Type": "application/json",
                                                       "Authorization": "Bearer " + self.key})
            res = conn.getresponse()
            if res.status != 200:
                raise RuntimeError(f"Board rejected {op} ({res.status})")
            data = json.loads(res.read(16384))
            if op == "open":
                self.session = data["session"]
            return data.get("pending")
        finally:
            conn.close()


def receive(queue):
    for line in sys.stdin:
        try:
            obj = json.loads(line)
            if not isinstance(obj, dict) or not isinstance(obj.get("decision"), dict) or not isinstance(obj.get("id"), str):
                raise ValueError
        except ValueError:
            print("Expected a JSON object with id and decision", file=sys.stderr)
            continue
        queue.put(obj)
    queue.put(None)


def run(client):
    queue = Queue(maxsize=8)
    threading.Thread(target=receive, args=(queue,), daemon=True).start()
    last = None
    try:
        pending = client.call("open")
        while True:
            current = pending and pending["id"]
            if current and current != last:
                print(json.dumps(pending, ensure_ascii=False), flush=True)
            last = current
            try:
                reply = queue.get(timeout=2)
            except Empty:
                pending = client.call("poll")
                continue
            if reply is None:
                break
            if reply["id"] != current:
                print("Ignored stale id", file=sys.stderr)
                continue
            pending = client.call("decide", id=current, decision=reply["decision"])
    finally:
        if client.session:
            try:
                client.call("close")
            except (OSError, ValueError, RuntimeError, http.client.HTTPException):
                pass  # A broken link also expires on the board.


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("origin", help="HTTP origin of the paired Gen2 board")
    args = parser.parse_args()
    for stream in (sys.stdin, sys.stdout):
        stream.reconfigure(encoding="utf-8")
    key = os.environ.get("DOLL_OS_CLIENT_KEY") or getpass.getpass("External AI code: ")
    try:
        run(Client(args.origin, key))
    except KeyboardInterrupt:
        pass
    except (ValueError, RuntimeError, OSError, http.client.HTTPException) as exc:
        sys.exit(str(exc))
