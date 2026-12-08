"""twin for agent/lsp/manager.py:_mark_broken_for_file."""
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
    PY_FN = "_mark_broken_for_file"
    C_FN = "_mark_broken_for_file"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = vars(self._mod).get("LSPService")
        if owner_cls is None:
            return "noclass"
        obj = owner_cls(enabled=False, wait_mode="document", wait_timeout=1.0, install_strategy="off", idle_timeout=0)
        r = obj._mark_broken_for_file(fx.get("path") or "x.py", RuntimeError("boom"))
        return "%s:%d" % (r, len(obj._broken))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
