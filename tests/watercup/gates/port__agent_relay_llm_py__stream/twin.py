"""twin for agent/relay_llm.py:stream."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/relay_llm.py"
    PY_FN = "stream"
    C_FN = "stream"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        cls = vars(self._mod).get("stream") or vars(self._mod).get("ManagedLlmStream")
        if cls is None:
            return "noclass"
        obj = cls({}, lambda req: iter([]), session_id="s1", name="n", model_name="m", finalizer=lambda: None)
        return type(obj).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
