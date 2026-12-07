"""twin for agent/models_dev.py:_find_model_entry."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/models_dev.py"
    PY_FN = "_find_model_entry"
    C_FN = "_find_model_entry"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        models = fx.get("models") or {"GPT-4O": {"id": "x"}}
        r = self._fn(models, fx.get("model") or "gpt-4o")
        return str(r.get("id")) if isinstance(r, dict) else str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
