"""twin for agent/auxiliary_client.py:_try_custom_endpoint."""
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
    PY_FN = "_try_custom_endpoint"
    C_FN = "_try_custom_endpoint"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_rt = getattr(mod, "_resolve_custom_runtime", None)
        try:
            if saved_rt is not None:
                mod._resolve_custom_runtime = lambda: (None, None, None)
            client, model = self._fn()
            return "%s|%s" % (client, model)
        finally:
            if saved_rt is not None:
                mod._resolve_custom_runtime = saved_rt

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
