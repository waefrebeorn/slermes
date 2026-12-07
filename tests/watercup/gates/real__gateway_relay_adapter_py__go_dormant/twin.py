"""twin for gateway/relay/adapter.py:go_dormant."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/relay/adapter.py"
    PY_FN = "go_dormant"
    C_FN = "go_dormant"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.RelayAdapter):
            pass
        import asyncio as _asyncio
        R = object.__new__(_Sub)
        mode = int(fx.get("mode") or 0)
        if mode == 0:
            R._transport = types.SimpleNamespace()
        elif mode == 1:
            async def _gd():
                return True
            R._transport = types.SimpleNamespace(go_dormant=_gd)
        else:
            def _gd_raise():
                raise RuntimeError("boom")
            R._transport = types.SimpleNamespace(go_dormant=_gd_raise)
        r = _asyncio.run(R.go_dormant())
        return "1" if r else "0"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
