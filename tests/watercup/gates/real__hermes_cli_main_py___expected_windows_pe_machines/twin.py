"""twin for hermes_cli/main.py:_expected_windows_pe_machines."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/main.py"
    PY_FN = "_expected_windows_pe_machines"
    C_FN = "_expected_windows_pe_machines"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import hermes_cli.main_desktop as _md
        saved_runnable = getattr(_md, "_windows_user_runnable_pe_machines", None)
        saved_native = getattr(_md, "_windows_native_machine", None)
        try:
            if saved_runnable is not None:
                _md._windows_user_runnable_pe_machines = lambda: fx.get("runnable")
            if saved_native is not None:
                _md._windows_native_machine = lambda: fx.get("native_machine") or ""
            r = self._fn()
            return ",".join(str(x) for x in sorted(r))
        finally:
            if saved_runnable is not None:
                _md._windows_user_runnable_pe_machines = saved_runnable
            if saved_native is not None:
                _md._windows_native_machine = saved_native

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
