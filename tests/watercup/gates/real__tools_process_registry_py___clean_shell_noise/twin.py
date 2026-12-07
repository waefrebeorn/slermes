"""twin for tools/process_registry.py:_clean_shell_noise."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "tools/process_registry.py"
    PY_FN = "_clean_shell_noise"
    C_FN = "_clean_shell_noise"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        cls = vars(self._mod)["ProcessRegistry"]
        return str(cls._clean_shell_noise(fx.get("text") or "no job control in this shell\nreal-output"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
