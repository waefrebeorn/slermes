"""twin for tools/skill_usage.py:curated_report."""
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
    PY_FN = "curated_report"
    C_FN = "curated_report"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_load = getattr(mod, "load_usage", None)
        saved_list = getattr(mod, "list_agent_created_skill_names", None)
        try:
            if saved_load is not None:
                mod.load_usage = lambda: {}
            if saved_list is not None:
                mod.list_agent_created_skill_names = lambda: []
            r = self._fn()
            return "count:%d" % len(r)
        finally:
            if saved_load is not None:
                mod.load_usage = saved_load
            if saved_list is not None:
                mod.list_agent_created_skill_names = saved_list

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
