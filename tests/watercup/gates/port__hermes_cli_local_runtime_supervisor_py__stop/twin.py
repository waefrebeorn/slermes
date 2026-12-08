"""twin for hermes_cli/local_runtime/supervisor.py:stop."""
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
    PY_FN = "stop"
    C_FN = "stop"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = vars(self._mod).get("LlamaServerSupervisor")
        if owner_cls is None:
            return "noclass"
        obj = owner_cls(Path("x/bin"), Path(tempfile.mkdtemp(prefix="ve-stop-")), port=9)
        return str(obj.stop())


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
