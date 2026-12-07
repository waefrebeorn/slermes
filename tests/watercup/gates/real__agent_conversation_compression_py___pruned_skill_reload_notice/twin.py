"""twin for agent/conversation_compression.py:_pruned_skill_reload_notice."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/conversation_compression.py"
    PY_FN = "_pruned_skill_reload_notice"
    C_FN = "_pruned_skill_reload_notice"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn(fx.get("messages") or [])
        return "notice:foo" if "skill_view(name='foo')" in r else ("empty" if r == "" else "other")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
