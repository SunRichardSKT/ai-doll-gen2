# SPDX-License-Identifier: AGPL-3.0-only
"""Read-only MCP connectivity check for one paired Gen2 device."""
import argparse
import asyncio
from getpass import getpass
from ipaddress import IPv4Address, IPv4Network
import json
import os

import httpx
from mcp import ClientSession
from mcp.client.streamable_http import streamable_http_client


def device_url(text):
    addr = IPv4Address(text)
    ranges = ("10.0.0.0/8", "172.16.0.0/12", "192.168.0.0/16")
    if not any(addr in IPv4Network(net) for net in ranges):
        raise ValueError("Expected a local IPv4 address")
    return f"http://{addr}/mcp"


async def check(url, token, *, transport=None):
    async with httpx.AsyncClient(
        headers={"Authorization": "Bearer " + token}, transport=transport,
        follow_redirects=False, trust_env=False, timeout=8,
    ) as client:
        async with streamable_http_client(url, http_client=client, terminate_on_close=False) as (rx, tx, _):
            async with ClientSession(rx, tx) as session:
                info = await session.initialize()
                names = {tool.name for tool in (await session.list_tools()).tools}
                if not {"doll_get_status", "get_gen2_live"} <= names:
                    raise ValueError("Missing Gen2 tools")
                result = await session.call_tool("doll_get_status", {})
                if result.isError or not result.content or result.content[0].type != "text":
                    raise ValueError("No status")
                data = json.loads(result.content[0].text)
                hardware = data["hardware"]
                if hardware.get("generation") != 2 or hardware.get("carrier") != "RevE":
                    raise ValueError("Unexpected board")
                return {"carrier": "RevE", "firmware": data["firmware"],
                        "protocol": info.protocolVersion, "tools": len(names)}


async def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("address", type=device_url, help="Paired device LAN IPv4 address")
    args = parser.parse_args()
    token = os.getenv("DOLL_MCP_TOKEN") or getpass("设备配对令牌: ")
    if not token or not token.isascii() or not token.isprintable():
        parser.error("请检查配对令牌")
    try:
        summary = await asyncio.wait_for(check(args.address, token), 20)
    except Exception:
        # Do not dump HTTP headers, raw device data, or nested transport errors.
        parser.exit(1, "检查未通过，请核对 RevE 板型、局域网地址、MCP 开关和配对令牌。\n")
    print(json.dumps(summary, ensure_ascii=False))


if __name__ == "__main__":
    asyncio.run(main())
