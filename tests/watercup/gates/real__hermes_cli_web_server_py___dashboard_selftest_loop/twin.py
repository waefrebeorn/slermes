"""twin for hermes_cli/web_server.py:_dashboard_selftest_loop."""
import asyncio
import contextlib
import importlib
import io
import json
import os
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_server.py"
    PY_FN = "_dashboard_selftest_loop"
    C_FN = "_dashboard_selftest_loop"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        async def _main():
            t = asyncio.create_task(self._fn())
            await asyncio.sleep(0)
            t.cancel()
            try:
                await t
            except asyncio.CancelledError:
                pass
            return str(t.cancelled())
        return str(asyncio.run(_main()))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
