"""twin for agent/lsp/manager.py:snapshot_baseline."""
import asyncio
import json
import os
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/lsp/manager.py"
    PY_FN = "snapshot_baseline"
    C_FN = "snapshot_baseline"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = vars(self._mod).get("LSPService")
        if owner_cls is None:
            return "noclass"
        obj = owner_cls(enabled=False, wait_mode="document", wait_timeout=1.0, install_strategy="off", idle_timeout=0)
        return str(obj.snapshot_baseline(fx.get("path") or "x.py"))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
