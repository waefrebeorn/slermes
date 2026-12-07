"""twin for gateway/run.py:_check_unavailable_skill."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/run.py"
    PY_FN = "_check_unavailable_skill"
    C_FN = "gw_unavailable_skill_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import tools.skills_tool as _st
        import agent.skill_utils as _su
        import hermes_constants as _hc
        mod = self._mod
        root = Path(tempfile.mkdtemp(prefix="wc_skills_"))
        sdir = root / "cat" / "skill-a"
        sdir.mkdir(parents=True)
        (sdir / "SKILL.md").write_text(fx.get("content") or "", encoding="utf-8")
        odir = root / "optional-skills" / "cat" / "skill-b"
        odir.mkdir(parents=True)
        (odir / "SKILL.md").write_text(fx.get("optional_content") or "", encoding="utf-8")
        saved = (_st._get_disabled_skill_names, _su.get_all_skills_dirs, _su.is_excluded_skill_path, _hc.get_optional_skills_dir, mod.project_root_str)
        try:
            _st._get_disabled_skill_names = lambda: set(fx.get("disabled") or [])
            _su.get_all_skills_dirs = lambda: [root]
            _su.is_excluded_skill_path = lambda p: False
            _hc.get_optional_skills_dir = lambda p=None: root / "optional-skills"
            mod.project_root_str = lambda: str(root)
            r = self._fn(fx.get("command") or "")
            return r if r is not None else "none"
        finally:
            _st._get_disabled_skill_names, _su.get_all_skills_dirs, _su.is_excluded_skill_path, _hc.get_optional_skills_dir, mod.project_root_str = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
