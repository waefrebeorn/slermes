"""twin for agent/context_compressor.py:_collect_protected_skill_names."""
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
    PY_FN = "_collect_protected_skill_names"
    C_FN = "_collect_protected_skill_names"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = mod._skill_view_call_sites
        try:
            sites = [(int(i), str(n)) for i, n in (fx.get("call_sites") or [])]
            mod._skill_view_call_sites = lambda messages: list(sites)
            msgs = [dict(m) for m in (fx.get("messages") or [])]
            r = self._fn(msgs, int(fx.get("prune_boundary") or 0))
            return ",".join(sorted(r))
        finally:
            mod._skill_view_call_sites = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
