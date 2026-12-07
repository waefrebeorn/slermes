"""twin for hermes_cli/gateway.py:_get_ancestor_pids."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/gateway.py"
    PY_FN = "_get_ancestor_pids"
    C_FN = "count"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import os as _os
        saved_fn = mod._get_parent_pid
        saved_getpid = _os.getpid
        pmap = {int(k): v for k, v in (fx.get("parent_map") or {}).items()}
        try:
            mod._get_parent_pid = lambda pid: pmap.get(pid)
            _os.getpid = lambda: int(fx.get("start_pid") or 0)
            r = self._fn()
            return ",".join(str(p) for p in sorted(r))
        finally:
            mod._get_parent_pid = saved_fn
            _os.getpid = saved_getpid

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
