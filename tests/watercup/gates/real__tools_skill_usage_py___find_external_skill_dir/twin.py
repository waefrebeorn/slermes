"""twin for tools/skill_usage.py:_find_external_skill_dir."""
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
    PY_FN = "_find_external_skill_dir"
    C_FN = "_find_external_skill_dir"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import tempfile as _tf
        td = Path(_tf.mkdtemp())
        stub = types.ModuleType("agent.skill_utils")
        stub.get_all_skills_dirs = lambda: [td, td]
        saved_su = sys.modules.get("agent.skill_utils")
        try:
            if saved_su is not None:
                _saved_gasd = getattr(saved_su, "get_all_skills_dirs", None)
                saved_su.get_all_skills_dirs = stub.get_all_skills_dirs
            else:
                sys.modules["agent.skill_utils"] = stub
                _saved_gasd = None
            r = self._fn(fx.get("skill_name") or "nope")
            return "None" if r is None else str(r)
        finally:
            if saved_su is None:
                sys.modules.pop("agent.skill_utils", None)
            elif _saved_gasd is not None:
                saved_su.get_all_skills_dirs = _saved_gasd

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
