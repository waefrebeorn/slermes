"""twin for gateway/run.py:_as_thread_info."""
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
    PY_FN = "_as_thread_info"
    C_FN = "gw_thread_info_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        _info = fx.get("info")
        if isinstance(_info, list):
            _info = tuple(_info)
        r = self._fn(_info)
        return "none" if r is None else r[0] + "|" + r[1]

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
