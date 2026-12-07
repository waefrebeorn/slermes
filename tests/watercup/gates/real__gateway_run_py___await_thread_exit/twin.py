"""twin for gateway/run.py:_await_thread_exit."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/run.py"
    PY_FN = "_await_thread_exit"
    C_FN = "gw_await_thread_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import asyncio as _aio
        class _Th:
            def is_alive(self):
                return bool(fx.get("alive"))
        thread = None if fx.get("none") else _Th()
        r = _aio.run(self._fn(thread, 0.05))
        return "1" if r else "0"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
