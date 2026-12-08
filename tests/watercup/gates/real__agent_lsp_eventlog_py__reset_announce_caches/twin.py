"""twin for agent/lsp/eventlog.py:reset_announce_caches."""
import json
import logging
import os
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/lsp/eventlog.py"
    PY_FN = "reset_announce_caches"
    C_FN = "reset_announce_caches"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        self._mod._announced_active.add(("s", "r"))
        self._mod._announced_no_root.add(("s", "f"))
        self._fn()
        return "%d:%d" % (len(self._mod._announced_active), len(self._mod._announced_no_root))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
