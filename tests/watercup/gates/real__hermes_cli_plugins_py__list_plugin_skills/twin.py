"""twin for hermes_cli/plugins.py:list_plugin_skills."""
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
    PY_FN = "list_plugin_skills"
    C_FN = "list_plugin_skills"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "list_plugin_skills" in vars(_v):
                owner_cls = _v
                break
        obj = object.__new__(owner_cls)
        obj._plugin_skills = {"plug:b": {"bare_name": "b"}, "plug:a": {"bare_name": "a"}, "other:c": {"bare_name": "c"}}
        return ",".join(str(x) for x in obj.list_plugin_skills(fx.get("plugin_name") or "plug"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
