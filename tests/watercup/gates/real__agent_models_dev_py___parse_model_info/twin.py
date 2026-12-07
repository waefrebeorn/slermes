"""twin for agent/models_dev.py:_parse_model_info."""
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
    PY_FN = "_parse_model_info"
    C_FN = "_parse_model_info"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn(fx.get("model_id") or "m1", fx.get("raw") or {"name": "Model One", "limit": {"context": 100}}, fx.get("provider_id") or "p1")
        return "%s|%s|%s" % (getattr(r, "id", "?"), getattr(r, "name", "?"), getattr(r, "context_window", "?"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
