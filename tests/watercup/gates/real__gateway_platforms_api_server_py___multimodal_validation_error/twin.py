"""twin for gateway/platforms/api_server.py:_multimodal_validation_error."""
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
    PY_FN = "_multimodal_validation_error"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        seen = {}
        def _err(msg, status, code=None, param=None, **kw):
            seen.update(msg=msg, status=status, code=code, param=param)
            return "ERRRESP"
        saved = mod._error_response
        try:
            mod._error_response = _err
            self._fn(ValueError(fx.get("exc_text") or ""), param=fx.get("param") or "")
            return "%s|%d|%s|%s" % (seen.get("msg"), seen.get("status"), seen.get("code"), seen.get("param"))
        finally:
            mod._error_response = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
