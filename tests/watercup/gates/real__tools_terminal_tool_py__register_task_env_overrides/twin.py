"""twin for tools/terminal_tool.py:register_task_env_overrides."""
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
    PY_FN = "register_task_env_overrides"
    C_FN = "register_task_env_overrides"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "_task_env_overrides", None)
        try:
            mod._task_env_overrides = {}
            self._fn(fx.get("task_id") or "t1", fx.get("overrides") or {})
            return "count:%d" % len(mod._task_env_overrides)
        finally:
            mod._task_env_overrides = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
