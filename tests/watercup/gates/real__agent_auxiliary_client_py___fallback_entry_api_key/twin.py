"""twin for agent/auxiliary_client.py:_fallback_entry_api_key."""
import json
import sys
import tempfile
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "_fallback_entry_api_key"
    C_FN = "*auxc_fallback_entry_api_key_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import agent.secret_scope as _ss
        saved = _ss.get_secret
        try:
            _ss.get_secret = lambda name: fx.get("secret")
            r = self._fn(fx.get("entry"))
            return "none" if r is None else r
        finally:
            _ss.get_secret = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
