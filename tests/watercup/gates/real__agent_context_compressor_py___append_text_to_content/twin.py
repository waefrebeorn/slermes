"""twin for agent/context_compressor.py:_append_text_to_content."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/context_compressor.py"
    PY_FN = "_append_text_to_content"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn(fx.get("content"), fx.get("text") or "", prepend=bool(fx.get("prepend")))
        if isinstance(r, list):
            return ",".join("%s:%s" % (p.get("type") if isinstance(p, dict) else "other", p.get("text") if isinstance(p, dict) else p) for p in r)
        return str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
