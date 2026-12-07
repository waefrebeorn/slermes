"""twin for agent/auxiliary_client.py:_try_openrouter."""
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
    PY_FN = "_try_openrouter"
    C_FN = "_try_openrouter"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "_aux_openrouter_settings", None)
        try:
            if saved is not None:
                mod._aux_openrouter_settings = lambda: (True, "paid/model")
            client, model = self._fn(model="paid/model")
            return "%s|%s" % (client, model)
        finally:
            if saved is not None:
                mod._aux_openrouter_settings = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
