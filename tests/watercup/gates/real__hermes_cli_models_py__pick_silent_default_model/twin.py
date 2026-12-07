"""twin for hermes_cli/models.py:pick_silent_default_model."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/models.py"
    PY_FN = "pick_silent_default_model"
    C_FN = "pick_silent_default_model"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return str(self._fn(fx.get("model_ids") or ["claude-opus-4-6", "gpt-5-mini"], fx.get("provider") or "openai"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
