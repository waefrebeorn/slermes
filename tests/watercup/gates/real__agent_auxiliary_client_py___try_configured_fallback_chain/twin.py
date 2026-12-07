"""twin for agent/auxiliary_client.py:_try_configured_fallback_chain."""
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
    PY_FN = "_try_configured_fallback_chain"
    C_FN = "_try_configured_fallback_chain"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        client, model, label = self._fn(fx.get("task") or "", "openai")
        return "%s|%s|%s" % (client, model, label)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
