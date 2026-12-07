"""twin for hermes_cli/gateway.py:_systemd_operational."""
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
    PY_FN = "_systemd_operational"
    C_FN = "_systemd_operational"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = mod._run_systemctl
        try:
            def _fake(args, system=False, **kw):
                if fx.get("raise_runtime"):
                    raise RuntimeError("boom")
                return types.SimpleNamespace(stdout=fx.get("stdout") or "")
            mod._run_systemctl = _fake
            return "1" if self._fn(system=bool(fx.get("system"))) else "0"
        finally:
            mod._run_systemctl = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
