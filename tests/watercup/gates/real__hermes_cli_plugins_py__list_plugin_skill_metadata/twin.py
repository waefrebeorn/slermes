"""twin for hermes_cli/plugins.py:list_plugin_skill_metadata."""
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
    PY_FN = "list_plugin_skill_metadata"
    C_FN = "list_plugin_skill_metadata"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "list_plugin_skill_metadata" in vars(_v):
                owner_cls = _v
                break
        obj = object.__new__(owner_cls)
        obj._plugin_skills = {"plug:b": {"description": "B", "frontmatter": {}}, "plug:a": {"description": "A", "frontmatter": {"x": 1}}}
        r = obj.list_plugin_skill_metadata()
        return ",".join(str(d.get("name")) for d in r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
