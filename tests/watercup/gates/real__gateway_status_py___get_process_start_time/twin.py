"""twin for gateway/status.py:_get_process_start_time."""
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
    PY_FN = "_get_process_start_time"
    C_FN = "_get_process_start_time"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        psutil_stub = types.ModuleType("psutil")
        class _Proc:
            def __init__(self, pid):
                self.pid = pid
        psutil_stub.Process = _Proc
        ident_stub = types.ModuleType("hermes_cli.process_identity")
        ident_stub.process_birth = lambda proc: fx.get("birth")
        saved_stdlib = mod.process_start_time_stdlib
        saved_ps = sys.modules.get("psutil")
        saved_id = sys.modules.get("hermes_cli.process_identity")
        try:
            sys.modules["psutil"] = psutil_stub
            sys.modules["hermes_cli.process_identity"] = ident_stub
            ticks = fx.get("stdlib_ticks")
            mod.process_start_time_stdlib = lambda pid: ticks if ticks else None
            if not fx.get("psutil_ok") and not ticks:
                ident_stub.process_birth = lambda proc: (_ for _ in ()).throw(RuntimeError("boom"))
            r = self._fn(int(fx.get("pid") or 4242))
            return str(r) if r is not None else "none"
        finally:
            if saved_ps is None:
                sys.modules.pop("psutil", None)
            else:
                sys.modules["psutil"] = saved_ps
            if saved_id is None:
                sys.modules.pop("hermes_cli.process_identity", None)
            else:
                sys.modules["hermes_cli.process_identity"] = saved_id
            mod.process_start_time_stdlib = saved_stdlib

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
