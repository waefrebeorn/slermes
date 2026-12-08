"""twin for hermes_cli/observability/shared_metrics_send_config.py:_endpoint_is_safe."""
import json
import os
import sqlite3
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone, UTC
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/observability/shared_metrics_send_config.py"
    PY_FN = "_endpoint_is_safe"
    C_FN = "_endpoint_is_safe"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return str(self._fn(fx.get("endpoint") or "https://example.com/x"))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
