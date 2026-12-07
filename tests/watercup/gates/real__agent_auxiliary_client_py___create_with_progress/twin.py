"""twin for agent/auxiliary_client.py:_create_with_progress."""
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
    PY_FN = "_create_with_progress"
    C_FN = "_create_with_progress"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_once = mod._create_with_progress_once
        def _boom(client, kwargs, task=None, force_stream=False, provider=""):
            raise RuntimeError("boom")
        try:
            mod._create_with_progress_once = _boom
            try:
                self._fn(types.SimpleNamespace(), {})
                return "returned"
            except RuntimeError:
                return "raise:RuntimeError"
        finally:
            mod._create_with_progress_once = saved_once

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
