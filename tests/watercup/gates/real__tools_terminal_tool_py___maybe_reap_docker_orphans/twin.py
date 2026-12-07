"""twin for tools/terminal_tool.py:_maybe_reap_docker_orphans."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "tools/terminal_tool.py"
    PY_FN = "_maybe_reap_docker_orphans"
    C_FN = "_maybe_reap_docker_orphans"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_ran = getattr(mod, "_docker_orphan_reaper_ran", None)
        try:
            mod._docker_orphan_reaper_ran = True
            r = self._fn(fx.get("container_config") or {})
            return "returned" if r is None else "value"
        finally:
            mod._docker_orphan_reaper_ran = saved_ran

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
