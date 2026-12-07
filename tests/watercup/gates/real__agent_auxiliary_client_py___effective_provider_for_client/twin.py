"""twin for agent/auxiliary_client.py:_effective_provider_for_client."""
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
    PY_FN = "_effective_provider_for_client"
    C_FN = "*auxc_effective_provider_for_client_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        client = types.SimpleNamespace(**fx["client"]) if isinstance(fx.get("client"), dict) else None
        return self._fn(client, fx.get("fallback") or "")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
