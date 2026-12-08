"""twin for hermes_cli/local_runtime/supervisor.py:_reap_orphaned_children."""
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
    PY_MODULE = "hermes_cli/local_runtime/supervisor.py"
    PY_FN = "_reap_orphaned_children"
    C_FN = "_reap_orphaned_children"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = vars(self._mod).get("LlamaServerSupervisor")
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        obj._job = None
        return str(obj._reap_orphaned_children())


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
