"""twin for gateway/run.py:_reclaim_stale."""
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
    PY_FN = "_reclaim_stale"
    C_FN = "*gw_reclaim_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import asyncio as _aio
        class _Coord:
            async def reclaim_stale_running_handoffs(self, error=None):
                if fx.get("raises"):
                    raise RuntimeError("boom")
                return [1] if fx.get("has_ids") else []
        class _Aio:
            coordination = _Coord()
        runner = types.SimpleNamespace(persistence=types.SimpleNamespace(aio=_Aio()) if fx.get("has_store") else None)
        _aio.run(self._fn(runner))
        if not fx.get("has_store"):
            return "none"
        if fx.get("raises"):
            return "swallowed"
        return "reclaimed" if fx.get("has_ids") else "clean"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
