"""twin for gateway/platforms/base.py:_parse_docker_volume_mounts."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/platforms/base.py"
    PY_FN = "_parse_docker_volume_mounts"
    C_FN = "gw_parse_docker_mounts_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import tools.terminal_scope as _ts
        mod = self._mod
        saved_tenv = _ts.terminal_env
        saved_resolve = mod._resolve_path
        try:
            _ts.terminal_env = lambda name, default="": fx.get("raw") or ""
            mod._resolve_path = lambda p, **kw: Path(str(p))
            r = self._fn()
            return ";".join("%s=%s" % (str(h).replace("\\", "/"), str(c).replace("\\", "/")) for h, c in r)
        finally:
            _ts.terminal_env = saved_tenv
            mod._resolve_path = saved_resolve

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
