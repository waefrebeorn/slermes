"""twin for gateway/run.py:_format_exec_approval_fallback."""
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
    PY_FN = "_format_exec_approval_fallback"
    C_FN = "gw_format_exec_approval_fallback"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return self._fn(fx.get("command") or "", fx.get("description") or "", fx.get("prefix") or "", allow_permanent=bool(fx.get("allow_permanent")), allow_session=bool(fx.get("allow_session")), smart_denied=bool(fx.get("smart_denied")))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
