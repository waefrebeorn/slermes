"""twin for hermes_cli/models.py:_fetch_anthropic_models."""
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
    PY_FN = "_fetch_anthropic_models"
    C_FN = "_fetch_anthropic_models"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        saved_ac = sys.modules.get("agent.anthropic_credentials")
        try:
            sys.modules["agent.anthropic_credentials"] = None
            r = self._fn()
            return "None" if r is None else str(r)
        finally:
            if saved_ac is None:
                sys.modules.pop("agent.anthropic_credentials", None)
            else:
                sys.modules["agent.anthropic_credentials"] = saved_ac

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
