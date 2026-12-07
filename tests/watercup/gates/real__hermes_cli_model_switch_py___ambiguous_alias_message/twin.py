"""twin for hermes_cli/model_switch.py:_ambiguous_alias_message."""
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
    PY_MODULE = "hermes_cli/model_switch.py"
    PY_FN = "_ambiguous_alias_message"
    C_FN = "_ambiguous_alias_message"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        err = types.SimpleNamespace(alias=fx.get("alias") or "x", provider=fx.get("provider") or "p", candidates=fx.get("candidates") or ["m1"])
        try:
            r = self._fn(err)
            return str(r)[:60]
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
