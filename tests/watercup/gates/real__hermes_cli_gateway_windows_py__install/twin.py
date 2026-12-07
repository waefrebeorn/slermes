"""twin for hermes_cli/gateway_windows.py:install."""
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
    PY_FN = "install"
    C_FN = "install"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = {k: getattr(mod, k, None) for k in ("_prompt_install_choices", "_write_task_script", "_install_scheduled_task", "_spawn_detached", "_is_running_as_admin", "get_task_name")}
        calls = []
        try:
            if saved.get("_prompt_install_choices") is not None:
                mod._prompt_install_choices = lambda *a, **kw: (True, True)
            if saved.get("_write_task_script") is not None:
                mod._write_task_script = lambda: Path("/h/gateway.cmd")
            if saved.get("get_task_name") is not None:
                mod.get_task_name = lambda: "HermesGateway"
            if saved.get("_install_scheduled_task") is not None:
                mod._install_scheduled_task = lambda name, sp: (True, "ok")
            if saved.get("_spawn_detached") is not None:
                mod._spawn_detached = lambda *a, **kw: calls.append("spawn") or 4242
            if saved.get("_is_running_as_admin") is not None:
                mod._is_running_as_admin = lambda: True
            r = self._fn()
            return "%s|%s" % (r, ",".join(calls))
        finally:
            for _k, _v in saved.items():
                if _v is not None:
                    setattr(mod, _k, _v)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
