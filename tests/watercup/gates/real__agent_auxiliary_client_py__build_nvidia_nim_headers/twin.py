"""twin for agent/auxiliary_client.py:build_nvidia_nim_headers."""
import json
import os
import sys
import tempfile
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "build_nvidia_nim_headers"
    C_FN = "*auxc_build_nvidia_nim_headers_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return json.dumps(self._fn(fx.get("u")))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
