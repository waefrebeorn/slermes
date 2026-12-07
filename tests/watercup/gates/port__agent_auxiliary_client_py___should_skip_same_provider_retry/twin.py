"""twin for agent/auxiliary_client.py:_should_skip_same_provider_retry."""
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
    PY_FN = "_should_skip_same_provider_retry"
    C_FN = "auxc_should_skip_same_provider_retry_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import types as _types
        failure = _types.SimpleNamespace(verdict=_types.SimpleNamespace(error_context=fx.get("verdict") or {}), error=fx.get("error") or "")
        return "1" if self._fn(fx.get("task"), failure) else "0"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
