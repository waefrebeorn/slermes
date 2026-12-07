"""twin for hermes_cli/models.py:_urlopen_model_catalog_request."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/models.py"
    PY_FN = "_urlopen_model_catalog_request"
    C_FN = "_urlopen_model_catalog_request"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        calls = []
        saved_open = getattr(mod, "open_credentialed_url", None)
        try:
            if saved_open is not None:
                mod.open_credentialed_url = lambda req, timeout=None, ssl_context=None: calls.append((req, timeout)) or "opened-resp"
            import urllib.request as _ur
            req = _ur.Request(fx.get("url") or "https://api.example/models")
            r = self._fn(req, timeout=1.0)
            return "opened" if calls else "silent"
        finally:
            if saved_open is not None:
                mod.open_credentialed_url = saved_open

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
