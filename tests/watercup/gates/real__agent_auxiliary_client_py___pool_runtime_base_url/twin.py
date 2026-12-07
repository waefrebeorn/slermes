"""twin for agent/auxiliary_client.py:_pool_runtime_base_url."""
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
    PY_FN = "_pool_runtime_base_url"
    C_FN = "*auxc_pool_runtime_base_url_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        e = fx.get("entry")
        entry = types.SimpleNamespace(**e) if isinstance(e, dict) else None
        import hermes_cli.auth as _auth
        saved = _auth._nous_inference_env_override
        try:
            _auth._nous_inference_env_override = lambda: fx.get("nous_env") or ""
            return self._fn(entry, fx.get("fallback") or "")
        finally:
            _auth._nous_inference_env_override = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
