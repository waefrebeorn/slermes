"""twin for hermes_cli/main.py:cmd_update."""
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
    PY_FN = "cmd_update"
    C_FN = "cmd_update"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        stub = types.ModuleType("hermes_cli.update_owning_install")
        calls = []
        stub.retarget_to_owning_install = lambda root: calls.append("retarget")
        saved_u = sys.modules.get("hermes_cli.update_owning_install")
        saved_pre = mod._update_preflight_handled
        try:
            sys.modules["hermes_cli.update_owning_install"] = stub
            mod._update_preflight_handled = lambda args: bool(fx.get("preflight"))
            self._fn(types.SimpleNamespace(gateway=False))
            return "|".join(calls) + "|preflight" if calls else "preflight"
        finally:
            if saved_u is None:
                sys.modules.pop("hermes_cli.update_owning_install", None)
            else:
                sys.modules["hermes_cli.update_owning_install"] = saved_u
            mod._update_preflight_handled = saved_pre

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
