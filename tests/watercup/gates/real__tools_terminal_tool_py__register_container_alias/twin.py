"""twin for tools/terminal_tool.py:register_container_alias."""
import json
import os
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "tools/terminal_tool.py"
    PY_FN = "register_container_alias"
    C_FN = "register_container_alias"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "_container_aliases", None)
        try:
            mod._container_aliases = {}
            self._fn(fx.get("child_task_id") or "child1", fx.get("parent_task_id"))
            return str(mod._container_aliases.get(fx.get("child_task_id") or "child1"))
        finally:
            mod._container_aliases = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
