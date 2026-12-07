"""twin for gateway/run.py:render_notice_line."""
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
    PY_FN = "render_notice_line"
    C_FN = "gw_render_notice_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        notice = types.SimpleNamespace(text=fx.get("text")) if fx.get("has_notice") else types.SimpleNamespace()
        return self._fn(notice)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
