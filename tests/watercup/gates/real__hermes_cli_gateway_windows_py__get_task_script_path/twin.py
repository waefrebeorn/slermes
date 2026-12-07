"""twin for hermes_cli/gateway_windows.py:get_task_script_path."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/gateway_windows.py"
    PY_FN = "get_task_script_path"
    C_FN = "get_task_script_path"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import tempfile as _tf
        td = Path(_tf.mkdtemp())
        mod = self._mod
        saved_home = getattr(mod, "_hermes_home", None)
        saved_name = getattr(mod, "get_task_name", None)
        try:
            if saved_home is not None:
                mod._hermes_home = lambda: td
            if saved_name is not None:
                mod.get_task_name = lambda: fx.get("task_name") or "HermesGateway"
            return self._fn().name
        finally:
            if saved_home is not None:
                mod._hermes_home = saved_home
            if saved_name is not None:
                mod.get_task_name = saved_name

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
