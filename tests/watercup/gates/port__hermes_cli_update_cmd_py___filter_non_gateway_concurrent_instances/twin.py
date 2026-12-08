"""twin for hermes_cli/update_cmd.py:_filter_non_gateway_concurrent_instances."""
import contextlib
import io
import json
import os
import subprocess
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/update_cmd.py"
    PY_FN = "_filter_non_gateway_concurrent_instances"
    C_FN = "_filter_non_gateway_concurrent_instances"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            r = self._fn(fx.get("matches") or [])
            return "None" if r is None else "count:%d" % len(r)
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
