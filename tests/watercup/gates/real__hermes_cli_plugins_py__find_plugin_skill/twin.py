"""twin for hermes_cli/plugins.py:find_plugin_skill."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/plugins.py"
    PY_FN = "find_plugin_skill"
    C_FN = "find_plugin_skill"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "find_plugin_skill" in vars(_v):
                owner_cls = _v
                break
        obj = object.__new__(owner_cls)
        obj._plugin_skills = {"plug:skill1": {"path": Path("/skills/plug/SKILL.md")}}
        r = obj.find_plugin_skill(fx.get("qualified_name") or "plug:skill1")
        return "None" if r is None else str(r).replace("\\", "/")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
