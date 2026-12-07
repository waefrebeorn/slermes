"""twin for agent/conversation_compression.py:_supported_compression_kwargs."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/conversation_compression.py"
    PY_FN = "_supported_compression_kwargs"
    C_FN = "_supported_compression_kwargs"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        if fx.get("kwargs_fn"):
            def _fn(messages=None, **kw):
                pass
        else:
            def _fn(messages=None, current_tokens=None):
                pass
        r = self._fn(_fn, current_tokens=fx.get("current_tokens"), focus_topic=fx.get("focus_topic"), force=True, memory_context=fx.get("memory_context") or "")
        return ",".join(sorted(r.keys()))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
