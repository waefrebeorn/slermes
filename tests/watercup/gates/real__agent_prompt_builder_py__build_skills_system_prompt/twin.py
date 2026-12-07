"""twin for agent/prompt_builder.py:build_skills_system_prompt."""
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
    PY_FN = "build_skills_system_prompt"
    C_FN = "build_skills_system_prompt"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_inner = getattr(mod, "_build_skills_system_prompt_inner", None)
        stub_pol = types.ModuleType("agent.safe_worker_policy")
        stub_pol.safe_worker_enabled = lambda: False
        saved_pol = sys.modules.get("agent.safe_worker_policy")
        try:
            sys.modules["agent.safe_worker_policy"] = stub_pol
            if saved_inner is not None:
                mod._build_skills_system_prompt_inner = lambda *a, **kw: "inner-text"
            try:
                r = self._fn(skills_dir_override=Path(tempfile.mkdtemp()))
                return "value:%s" % str(r)[:40]
            except Exception as exc:
                return "exc:%s" % type(exc).__name__
        finally:
            if saved_inner is not None:
                mod._build_skills_system_prompt_inner = saved_inner
            if saved_pol is None:
                sys.modules.pop("agent.safe_worker_policy", None)
            else:
                sys.modules["agent.safe_worker_policy"] = saved_pol

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
