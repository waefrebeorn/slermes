"""twin for agent/lsp/client.py:add_workspace_folder."""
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
    PY_FN = "add_workspace_folder"
    C_FN = "add_workspace_folder"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = vars(self._mod).get("LSPClient")
        if owner_cls is None:
            for _v in vars(self._mod).values():
                if isinstance(_v, type) and "add_workspace_folder" in vars(_v):
                    owner_cls = _v
                    break
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        obj.workspace_folders = []
        async def _notify(method, params):
            return None
        obj._send_notification = _notify
        target = str(Path(tempfile.mkdtemp()) / "proj")
        asyncio.run(obj.add_workspace_folder(target))
        return "count:%d" % len(obj.workspace_folders)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
