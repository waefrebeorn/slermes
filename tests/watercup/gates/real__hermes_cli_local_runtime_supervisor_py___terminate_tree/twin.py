"""twin for hermes_cli/local_runtime/supervisor.py:_terminate_tree."""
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
    PY_FN = "_terminate_tree"
    C_FN = "_terminate_tree"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = vars(self._mod).get("LlamaServerSupervisor")
        if owner_cls is None:
            return "noclass"
        class _Fake:
            pid = 999999
            terminated = False
            killed = False
            def terminate(self):
                type(self).terminated = True
            def wait(self, timeout=None):
                return 0
            def kill(self):
                type(self).killed = True
            def poll(self):
                return 0
        fake = _Fake()
        r = owner_cls._terminate_tree(fake)
        return "%s:%s:%s" % (r, fake.terminated, fake.killed)


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
