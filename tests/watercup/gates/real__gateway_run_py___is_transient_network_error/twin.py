"""twin for gateway/run.py:_is_transient_network_error."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/run.py"
    PY_FN = "_is_transient_network_error"
    C_FN = "gw_transient_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        names = fx.get("chain") or []
        exc = None
        for nm in reversed(names):
            cls = type(nm, (Exception,), {})
            cur = cls(nm)
            if exc is not None:
                cur.__cause__ = exc
            exc = cur
        return "1" if self._fn(exc if exc is not None else ValueError("x")) else "0"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
