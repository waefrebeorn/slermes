"""twin for tools/skill_usage.py:list_agent_created_skill_names."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "tools/skill_usage.py"
    PY_FN = "list_agent_created_skill_names"
    C_FN = "list_agent_created_skill_names"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_scan = getattr(mod, "_scan_local_skills", None)
        saved_prune = getattr(mod, "_prune_builtins_enabled", None)
        try:
            if saved_prune is not None:
                mod._prune_builtins_enabled = lambda: False
            if saved_scan is not None:
                mod._scan_local_skills = lambda pred: fx.get("names") or ["s1"]
            return ",".join(str(x) for x in self._fn())
        finally:
            if saved_prune is not None:
                mod._prune_builtins_enabled = saved_prune
            if saved_scan is not None:
                mod._scan_local_skills = saved_scan

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
