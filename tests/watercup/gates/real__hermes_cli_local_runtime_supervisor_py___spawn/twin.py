"""twin for hermes_cli/local_runtime/supervisor.py:_spawn."""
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
    PY_FN = "_spawn"
    C_FN = "_spawn"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = vars(self._mod).get("LlamaServerSupervisor")
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        obj.binary = Path("zz-nonexistent-llama-server")
        obj.models_dir = Path(tempfile.mkdtemp(prefix="ve-spawn-"))
        obj.port = 9
        obj.models_max = 4
        obj.api_key = "k"
        obj.extra_args = []
        obj.log_path = Path(tempfile.mkdtemp(prefix="ve-spawnlog-")) / "log.txt"
        obj.preset_path = None
        obj.proc = None
        obj._job = None
        obj._log_handle = None
        try:
            r = obj._spawn()
            return str(r)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
