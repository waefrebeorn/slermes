"""twin for tools/mcp/oauth.py:_authorization_code_result."""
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
    PY_FN = "_authorization_code_result"
    C_FN = "_authorization_code_result"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        saved = sys.modules.get("mcp.shared.auth")
        try:
            sys.modules["mcp.shared.auth"] = None
            r = self._fn(fx.get("code") or "abc", fx.get("state") or "st")
            if isinstance(r, tuple):
                return "|".join(str(x) for x in r)
            return "obj:%s" % type(r).__name__
        finally:
            if saved is None:
                sys.modules.pop("mcp.shared.auth", None)
            else:
                sys.modules["mcp.shared.auth"] = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
