"""twin for agent/skill_utils.py:is_quarantined_project_skill."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/skill_utils.py"
    PY_FN = "is_quarantined_project_skill"
    C_FN = "is_quarantined_project_skill"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("tools.skills_guard")
        def _boom(*a, **kw):
            raise RuntimeError("scan fail")
        stub.scan_skill_cached = _boom
        saved = sys.modules.get("tools.skills_guard")
        skill_md = Path(tempfile.mkdtemp()) / "SKILL.md"
        skill_md.write_text("x")
        try:
            sys.modules["tools.skills_guard"] = stub
            return str(self._fn(skill_md))
        finally:
            if saved is None:
                sys.modules.pop("tools.skills_guard", None)
            else:
                sys.modules["tools.skills_guard"] = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
