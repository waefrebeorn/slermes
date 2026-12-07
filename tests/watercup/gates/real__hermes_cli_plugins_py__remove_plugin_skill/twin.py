"""twin for hermes_cli/plugins.py:remove_plugin_skill."""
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
    PY_FN = "remove_plugin_skill"
    C_FN = "remove_plugin_skill"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "remove_plugin_skill" in vars(_v):
                owner_cls = _v
                break
        obj = object.__new__(owner_cls)
        obj._plugin_skills = {"plug:a": {"path": "/x"}, "plug:b": {"path": "/y"}}
        obj.remove_plugin_skill(fx.get("qualified_name") or "plug:a")
        return ",".join(sorted(obj._plugin_skills.keys()))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
