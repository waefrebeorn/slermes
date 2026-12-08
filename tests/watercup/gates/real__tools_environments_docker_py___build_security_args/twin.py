"""twin for tools/environments/docker.py:_build_security_args."""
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
    PY_FN = "_build_security_args"
    C_FN = "_build_security_args"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            r = self._fn(fx.get("run_as_host_user") if "run_as_host_user" in fx else False)
            return "count:%d" % len(r) if isinstance(r, list) else str(r)
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
