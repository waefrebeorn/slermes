"""twin for agent/relay_llm.py:_codec."""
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
    PY_FN = "_codec"
    C_FN = "_codec"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn(types.SimpleNamespace(codecs=None), fx.get("metadata"))
        return "None" if r is None else "value:%s" % type(r).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
