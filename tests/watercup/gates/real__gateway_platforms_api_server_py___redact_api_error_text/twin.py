"""twin for gateway/platforms/api_server.py:_redact_api_error_text."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/platforms/api_server.py"
    PY_FN = "_redact_api_error_text"
    C_FN = "gw_apis_clean_log_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = mod.redact_sensitive_text
        try:
            mod.redact_sensitive_text = lambda text, force=False: fx.get("redacted")
            return self._fn(fx.get("value"), limit=int(fx["limit"]) if fx.get("limit") is not None else None)
        finally:
            mod.redact_sensitive_text = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
