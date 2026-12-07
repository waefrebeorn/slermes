"""twin for hermes_cli/models.py:normalize_opencode_base_url."""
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
    PY_FN = "normalize_opencode_base_url"
    C_FN = "normalize_opencode_base_url"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return str(self._fn(fx.get("provider_id") or "opencode", fx.get("api_mode") or "anthropic_messages", fx.get("base_url") or "https://opencode.ai/zen/v1"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
