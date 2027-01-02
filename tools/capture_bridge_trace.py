#!/usr/bin/env python3
"""Append timestamped LIN trace and dropped-frame diagnostics over ESPHome's log API."""

import argparse
import asyncio
import re
from datetime import datetime
from pathlib import Path

from aioesphomeapi import APIClient, LogLevel


ANSI = re.compile(r"\x1b\[[0-9;]*m")
TRACE_TAGS = ("[LIN_TRACE:", "[LIN_DIAG:")


async def capture(host, destination):
    with destination.open("a", buffering=1) as output:
        def record(line):
            stamp = datetime.now().astimezone().isoformat(timespec="milliseconds")
            output.write(f"{stamp} {line}\n")

        while True:
            disconnected = asyncio.Event()
            client = APIClient(host, 6053, provide_time=False)

            async def on_stop(_expected):
                disconnected.set()

            def on_log(message):
                line = ANSI.sub("", message.message.decode("utf-8", errors="replace"))
                if any(tag in line for tag in TRACE_TAGS):
                    record(line)

            try:
                await client.connect(on_stop=on_stop, login=True, log_errors=False)
                info = await client.device_info()
                record(f"CONNECTED {info.name} {info.project_version}")
                client.subscribe_logs(on_log, log_level=LogLevel.LOG_LEVEL_INFO)
                await disconnected.wait()
                record("DISCONNECTED")
            except Exception as error:
                record(f"API_ERROR {type(error).__name__}: {error}")
            finally:
                await client.disconnect()
            await asyncio.sleep(1)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("host", help="ESPHome bridge address")
    parser.add_argument("destination", type=Path, help="Log file to append to")
    arguments = parser.parse_args()
    try:
        asyncio.run(capture(arguments.host, arguments.destination))
    except KeyboardInterrupt:
        pass
