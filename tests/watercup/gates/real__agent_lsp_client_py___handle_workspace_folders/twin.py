"""twin for agent/lsp/client.py:_handle_workspace_folders."""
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
    PY_FN = "_handle_workspace_folders"
    C_FN = "_handle_workspace_folders"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = vars(self._mod).get("LSPClient")
        if owner_cls is None:
            for _v in vars(self._mod).values():
                if isinstance(_v, type) and "_handle_workspace_folders" in vars(_v):
                    owner_cls = _v
                    break
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        obj._workspace_folders = lambda: []
        r = asyncio.run(obj._handle_workspace_folders({}))
        return "count:%d" % len(r) if isinstance(r, list) else str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
