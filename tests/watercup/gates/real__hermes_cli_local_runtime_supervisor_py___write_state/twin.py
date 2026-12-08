"""twin for hermes_cli/local_runtime/supervisor.py:_write_state."""
import contextlib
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
    PY_FN = "_write_state"
    C_FN = "_write_state"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = vars(self._mod).get("LlamaServerSupervisor")
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        obj.port = 12345
        obj.api_key = "k"
        obj.proc = types.SimpleNamespace(pid=os.getpid())
        target = Path(tempfile.mkdtemp(prefix="ve-state-")) / "server.json"
        self._mod.state_path = lambda: target
        obj._write_state()
        data = json.loads(target.read_text(encoding="utf-8"))
        return "%s:%s" % (data.get("pid") == os.getpid(), data.get("base_url"))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
