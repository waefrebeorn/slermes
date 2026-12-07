"""twin for agent/moa_loop.py:_run_reference."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/moa_loop.py"
    PY_FN = "_run_reference"
    C_FN = "_run_reference"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_rt = getattr(mod, "_slot_runtime", None)
        def _boom(slot):
            raise RuntimeError("no runtime")
        try:
            if saved_rt is not None:
                mod._slot_runtime = _boom
            r = self._fn(fx.get("slot") or {"provider": "p", "model": "m"}, [])
            return str(r[1])[:8] if isinstance(r, tuple) else str(r)[:40]
        except Exception as exc:
            return "exc:%s" % type(exc).__name__
        finally:
            if saved_rt is not None:
                mod._slot_runtime = saved_rt

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
