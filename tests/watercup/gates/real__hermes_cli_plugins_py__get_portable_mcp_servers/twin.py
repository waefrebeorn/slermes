"""twin for hermes_cli/plugins.py:get_portable_mcp_servers."""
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
    PY_FN = "get_portable_mcp_servers"
    C_FN = "get_portable_mcp_servers"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "get_portable_mcp_servers" in vars(_v):
                owner_cls = _v
                break
        obj = object.__new__(owner_cls)
        obj._portable_mcp_servers = {"srv1": {"url": "https://x.example"}}
        r = obj.get_portable_mcp_servers()
        r["srv1"]["url"] = "mutated"
        return "%s|%s" % (",".join(sorted(r.keys())), obj._portable_mcp_servers["srv1"]["url"])

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
