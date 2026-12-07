"""twin for tools/mcp/oauth.py:_invalidate_tokens_on_client_change."""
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
    PY_FN = "_invalidate_tokens_on_client_change"
    C_FN = "_invalidate_tokens_on_client_change"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        missing = Path(tempfile.mkdtemp()) / "client.json"
        storage = types.SimpleNamespace(_client_info_path=lambda: missing)
        r = self._fn(storage, fx.get("new_client_id") or "cid", None)
        return "returned" if r is None else "value"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
