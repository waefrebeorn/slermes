"""twin for agent/prompt_builder.py:_build_skills_system_prompt_inner."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/prompt_builder.py"
    PY_FN = "_build_skills_system_prompt_inner"
    C_FN = "_build_skills_system_prompt_inner"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = {}
        for _n in ("_current_session_platform_hint", "get_disabled_skill_names", "_plugin_skill_prompt_rows"):
            if hasattr(mod, _n):
                saved[_n] = getattr(mod, _n)
        try:
            if "_current_session_platform_hint" in saved:
                mod._current_session_platform_hint = lambda: ""
            if "get_disabled_skill_names" in saved:
                mod.get_disabled_skill_names = lambda hint: set()
            if "_plugin_skill_prompt_rows" in saved:
                mod._plugin_skill_prompt_rows = lambda *a, **kw: []
            try:
                r = self._fn(Path(tempfile.mkdtemp()), [], None, None, None)
                return "len:%d" % len(r) if isinstance(r, str) else "value:%s" % type(r).__name__
            except Exception as exc:
                return "exc:%s" % type(exc).__name__
        finally:
            for _n, _v in saved.items():
                setattr(mod, _n, _v)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
