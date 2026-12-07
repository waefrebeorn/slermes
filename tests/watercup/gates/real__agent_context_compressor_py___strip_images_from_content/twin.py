"""twin for agent/context_compressor.py:_strip_images_from_content."""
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
    PY_FN = "_strip_images_from_content"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads("PLACEHOLDER_FIX") if False else json.loads(inp)
        r = self._fn(fx.get("content"))
        if isinstance(r, str):
            return r
        if r is None:
            return "none"
        parts = []
        for p in r:
            if isinstance(p, dict):
                parts.append("%s:%s" % (p.get("type"), p.get("text")))
            else:
                parts.append("other:%s" % (p,))
        return ",".join(parts)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
