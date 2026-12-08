"""twin for agent/shell_hooks.py:_resolve_effective_accept."""
import json
import os
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/shell_hooks.py"
    PY_FN = "_resolve_effective_accept"
    C_FN = "_resolve_effective_accept"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        os.environ.pop("HERMES_ACCEPT_HOOKS", None)
        mod = self._mod
        saved_pa = getattr(mod, "_process_accept", None)
        try:
            if saved_pa is not None:
                mod._process_accept = False
            return str(self._fn(fx.get("cfg") or {}, False))
        finally:
            if saved_pa is not None:
                mod._process_accept = saved_pa

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
