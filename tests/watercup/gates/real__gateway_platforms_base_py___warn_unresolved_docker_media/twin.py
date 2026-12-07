"""twin for gateway/platforms/base.py:_warn_unresolved_docker_media."""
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
    PY_FN = "_warn_unresolved_docker_media"
    C_FN = "*gw_warn_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_active = mod._docker_env_active
        warned = []
        saved_warn = mod.logger.warning
        try:
            mod._docker_env_active = lambda: bool(fx.get("docker_active"))
            mod.logger.warning = lambda *a, **kw: warned.append(1)
            self._fn(Path("/workspace/x.png"), "k1", "reason", quiet=bool(fx.get("quiet")))
            return "warned" if warned else "quiet"
        finally:
            mod._docker_env_active = saved_active
            mod.logger.warning = saved_warn

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
