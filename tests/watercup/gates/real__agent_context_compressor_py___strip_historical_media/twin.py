"""twin for agent/context_compressor.py:_strip_historical_media."""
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
    PY_FN = "_strip_historical_media"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads("PLACEHOLDER_FIX") if False else json.loads(inp)
        r = self._fn(fx.get("messages") or [], range(0, 0) if fx.get("spared") is None else fx.get("spared"))
        out = []
        for m in r:
            content = m.get("content") if isinstance(m, dict) else None
            if isinstance(content, str):
                rendered = content
            elif isinstance(content, list):
                rendered = ",".join("%s:%s" % (p.get("type"), p.get("text")) if isinstance(p, dict) else "other:%s" % (p,) for p in content)
            else:
                rendered = str(content)
            out.append("%s:%s" % (m.get("role") if isinstance(m, dict) else "", rendered))
        return ";".join(out)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
