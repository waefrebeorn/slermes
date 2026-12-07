"""twin for hermes_cli/gateway.py:_filter_venv_launcher_stubs."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/gateway.py"
    PY_FN = "_filter_venv_launcher_stubs"
    C_FN = "_filter_venv_launcher_stubs"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        psutil_stub = types.ModuleType("psutil")
        class _NoSuch(Exception):
            pass
        class _Access(Exception):
            pass
        psutil_stub.NoSuchProcess = _NoSuch
        psutil_stub.AccessDenied = _Access
        class _Proc:
            def __init__(self, pid):
                self._pid = pid
            def ppid(self):
                m = fx.get("ppid_map") or {}
                key = str(self._pid)
                if key not in m:
                    raise _NoSuch(self._pid)
                return m[key]
            def cmdline(self):
                m = fx.get("cmdline_map") or {}
                key = str(self._pid)
                if key not in m:
                    raise _NoSuch(self._pid)
                return list(m[key] or [])
        psutil_stub.Process = _Proc
        saved_psutil = sys.modules.get("psutil")
        try:
            sys.modules["psutil"] = psutil_stub
            r = self._fn(list(fx.get("pids") or []))
            return ",".join(str(p) for p in r)
        finally:
            if saved_psutil is None:
                sys.modules.pop("psutil", None)
            else:
                sys.modules["psutil"] = saved_psutil


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
