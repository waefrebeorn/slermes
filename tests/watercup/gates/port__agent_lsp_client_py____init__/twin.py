"""twin for agent/lsp/client.py:__init__."""
import asyncio
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/lsp/client.py"
    PY_FN = "__init__"
    C_FN = "__init__"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = vars(self._mod).get("LSPClient")
        if owner_cls is None:
            for _v in vars(self._mod).values():
                if isinstance(_v, type) and "_connection_is_open" in vars(_v):
                    owner_cls = _v
                    break
        if owner_cls is None:
            return "noclass"
        obj = owner_cls(server_id=fx.get("server_id") or "s1", workspace_root=str(Path(tempfile.mkdtemp())), command=["x"])
        return str(getattr(obj, "server_id", "?"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
