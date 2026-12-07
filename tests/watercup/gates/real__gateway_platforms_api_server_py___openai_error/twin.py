"""twin for gateway/platforms/api_server.py:_openai_error."""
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
    PY_FN = "_openai_error"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = mod._redact_api_error_text
        try:
            mod._redact_api_error_text = lambda m, limit=None: fx.get("redacted_message")
            r = self._fn(fx.get("message") or "", fx.get("err_type") or "invalid_request_error", fx.get("param"), fx.get("code"))
            e = r["error"]
            return "%s|%s|%s|%s" % (e["message"], e["type"], e["param"] or "none", e["code"] or "none")
        finally:
            mod._redact_api_error_text = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
