"""twin for tools/mcp/oauth.py:_is_valid_cimd_url."""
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
    PY_FN = "_is_valid_cimd_url"
    C_FN = "_is_valid_cimd_url"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        saved = {}
        for _n in ("mcp", "mcp.client", "mcp.client.auth", "mcp.client.auth.utils"):
            saved[_n] = sys.modules.get(_n)
        utils = types.ModuleType("mcp.client.auth.utils")
        utils.is_valid_client_metadata_url = lambda url: False
        try:
            sys.modules["mcp"] = types.ModuleType("mcp")
            sys.modules["mcp.client"] = types.ModuleType("mcp.client")
            sys.modules["mcp.client.auth"] = types.ModuleType("mcp.client.auth")
            sys.modules["mcp.client.auth.utils"] = utils
            return str(self._fn(fx.get("url") or "https://example.com/client"))
        finally:
            for _n, _v in saved.items():
                if _v is None:
                    sys.modules.pop(_n, None)
                else:
                    sys.modules[_n] = _v

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
