"""twin for agent/auxiliary_client.py:_try_nous."""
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
    PY_FN = "_try_nous"
    C_FN = "_try_nous"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = {k: getattr(mod, k, None) for k in ("_read_nous_auth", "_resolve_nous_runtime_api", "_mark_provider_unhealthy")}
        try:
            if saved.get("_read_nous_auth") is not None:
                mod._read_nous_auth = lambda: {}
            if saved.get("_resolve_nous_runtime_api") is not None:
                mod._resolve_nous_runtime_api = lambda force_refresh=False: None
            if saved.get("_mark_provider_unhealthy") is not None:
                mod._mark_provider_unhealthy = lambda *a, **kw: None
            client, model = self._fn()
            return "%s|%s" % (client, model)
        finally:
            for _k, _v in saved.items():
                if _v is not None:
                    setattr(mod, _k, _v)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
