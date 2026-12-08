"""twin for gateway/run.py:start_gateway."""
import asyncio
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
    PY_MODULE = "gateway/run.py"
    PY_FN = "start_gateway"
    C_FN = "start_gateway"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        saved = None
        boot_mod = None
        try:
            import gateway.run_bootstrap as _boot
            boot_mod = _boot
            saved = getattr(_boot, "start_gateway", None)
            if saved is not None:
                async def _fake(*a, **kw):
                    return False
                _boot.start_gateway = _fake
        except Exception:
            pass
        try:
            r = asyncio.run(self._fn())
            return str(r)
        except Exception as exc:
            return "exc:%s" % type(exc).__name__
        finally:
            if boot_mod is not None and saved is not None:
                boot_mod.start_gateway = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
