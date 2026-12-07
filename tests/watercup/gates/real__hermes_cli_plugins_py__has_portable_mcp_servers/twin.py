"""twin for hermes_cli/plugins.py:has_portable_mcp_servers."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/plugins.py"
    PY_FN = "has_portable_mcp_servers"
    C_FN = "has_portable_mcp_servers"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "has_portable_mcp_servers" in vars(_v):
                owner_cls = _v
                break
        obj = object.__new__(owner_cls)
        obj._portable_mcp_servers = dict(fx.get("servers") or {})
        return str(obj.has_portable_mcp_servers())

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
