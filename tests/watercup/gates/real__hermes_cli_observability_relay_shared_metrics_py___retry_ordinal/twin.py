"""twin for hermes_cli/observability/relay_shared_metrics.py:_retry_ordinal."""
import contextlib
import contextvars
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
    PY_MODULE = "hermes_cli/observability/relay_shared_metrics.py"
    PY_FN = "_retry_ordinal"
    C_FN = "_retry_ordinal"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return str(self._fn({}))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
