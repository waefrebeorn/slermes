"""twin for tools/environments/docker.py:_container_finished_at."""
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
    PY_MODULE = "tools/environments/docker.py"
    PY_FN = "_container_finished_at"
    C_FN = "_container_finished_at"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_q = getattr(mod, "_docker_query", None)
        try:
            if saved_q is not None:
                mod._docker_query = lambda *a, **kw: types.SimpleNamespace(returncode=0, stdout=fx.get("stdout") or "")
            try:
                r = self._fn("docker", fx.get("container_id") or "abc123")
                return "None" if r is None else str(r)
            except Exception as exc:
                return "exc:%s" % type(exc).__name__
        finally:
            if saved_q is not None:
                mod._docker_query = saved_q

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
