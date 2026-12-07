"""twin for tools/mcp/oauth.py:_maybe_preregister_client."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "tools/mcp/oauth.py"
    PY_FN = "_maybe_preregister_client"
    C_FN = "_maybe_preregister_client"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        storage = types.SimpleNamespace()
        r = self._fn(storage, fx.get("cfg") or {}, types.SimpleNamespace())
        return "returned" if r is None else "value"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
