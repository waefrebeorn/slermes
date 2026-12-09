"""twin for agent/verification_evidence.py:_utc_now."""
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
    PY_MODULE = "agent/verification_evidence.py"
    PY_FN = "_utc_now"
    C_FN = "_utc_now"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            # Strengthened: the generated twin rendered only
            # startswith("20") (always True). Render a format
            # projection of the real output: year|T-separator|
            # dot count|offset suffix. Clock values themselves
            # cannot match across two calls; the ISO-8601 shape
            # (with microseconds and +00:00) is the contract.
            s = self._fn()
            return "%s|%s|%d|%s" % (s[:4], s[10:11] == "T", s.count("."), s.endswith("+00:00"))
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
