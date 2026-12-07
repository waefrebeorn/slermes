"""twin for gateway/run.py:_redact_gateway_user_facing_secrets."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/run.py"
    PY_FN = "_redact_gateway_user_facing_secrets"
    C_FN = "gw_redact_secrets"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return self._fn(fx.get("text") or "")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
