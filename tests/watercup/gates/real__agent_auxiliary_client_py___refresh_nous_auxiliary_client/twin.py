"""twin for agent/auxiliary_client.py:_refresh_nous_auxiliary_client."""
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
    PY_FN = "_refresh_nous_auxiliary_client"
    C_FN = "_refresh_nous_auxiliary_client"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_resolve = getattr(mod, "_resolve_nous_runtime_api", None)
        try:
            if saved_resolve is not None:
                mod._resolve_nous_runtime_api = lambda **kw: None
            client, model = self._fn(cache_provider="nous", model="m1", async_mode=False)
            return "%s|%s" % (client, model)
        finally:
            if saved_resolve is not None:
                mod._resolve_nous_runtime_api = saved_resolve

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
