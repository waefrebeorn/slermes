"""twin for agent/context_compressor.py:_last_template_visible_role."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/context_compressor.py"
    PY_FN = "_last_template_visible_role"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        roles = list(fx.get("visible_roles") or [])
        saved = mod._template_visible_role
        try:
            mod._template_visible_role = lambda m: roles[m.get("i")] if isinstance(m, dict) else None
            msgs = [{"i": i} for i in range(len(roles))]
            r = self._fn(msgs)
            return r if r else "none"
        finally:
            mod._template_visible_role = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
