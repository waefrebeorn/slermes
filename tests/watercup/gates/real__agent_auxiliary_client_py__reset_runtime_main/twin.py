"""twin for agent/auxiliary_client.py:reset_runtime_main."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "reset_runtime_main"
    C_FN = "aux__reset_runtime_main"

    def call(self, inp, inputs, idx=0):
        mod = self._mod
        saved = mod._normalize_main_runtime(None)
        token = mod.set_runtime_main("openai", "gpt-4o")
        try:
            self._fn(token)
            return mod._runtime_main_value("provider")
        finally:
            mod._RUNTIME_MAIN_CONTEXT.set(saved or None)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
