"""twin for tools/mcp/oauth.py:_is_figma_remote_mcp."""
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
    PY_FN = "_is_figma_remote_mcp"
    C_FN = "_is_figma_remote_mcp"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return str(self._fn(fx.get("server_name") or "figma", fx.get("server_url") or "https://mcp.figma.com/mcp"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
