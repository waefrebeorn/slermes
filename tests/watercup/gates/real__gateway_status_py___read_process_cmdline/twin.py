"""twin for gateway/status.py:_read_process_cmdline."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/status.py"
    PY_FN = "_read_process_cmdline"
    C_FN = "_read_process_cmdline"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        psutil_stub = types.ModuleType("psutil")
        class _Proc:
            def __init__(self, pid):
                self.pid = pid
            def cmdline(self):
                if fx.get("psutil_raises"):
                    raise RuntimeError("denied")
                return list(fx.get("cmdline_parts") or [])
        psutil_stub.Process = _Proc
        saved_ps = sys.modules.get("psutil")
        try:
            sys.modules["psutil"] = psutil_stub
            r = self._fn(int(fx.get("pid") or 4242))
            return r if r else "none"
        finally:
            if saved_ps is None:
                sys.modules.pop("psutil", None)
            else:
                sys.modules["psutil"] = saved_ps

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
