"""twin for hermes_cli/model_switch.py:_bare_custom_provider_def."""
import json
import os
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/model_switch.py"
    PY_FN = "_bare_custom_provider_def"
    C_FN = "_bare_custom_provider_def"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return "None" if self._fn(fx.get("base_url") or "") is None else "value"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
