"""twin for hermes_cli/gateway_windows.py:_write_task_script."""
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
    PY_FN = "_write_task_script"
    C_FN = "_write_task_script"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        calls = []
        saved = {k: getattr(mod, k, None) for k in ("_launcher_scripts", "_write_launcher_scripts")}
        try:
            if saved.get("_launcher_scripts") is not None:
                mod._launcher_scripts = lambda: [(Path("/h/gateway.cmd"), "cmd-text"), (Path("/h/gateway.vbs"), "vbs-text")]
            if saved.get("_write_launcher_scripts") is not None:
                mod._write_launcher_scripts = lambda scripts: calls.append(len(scripts))
            r = self._fn()
            return "%s|%s" % (r.name, calls[0] if calls else -1)
        finally:
            for _k, _v in saved.items():
                if _v is not None:
                    setattr(mod, _k, _v)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
