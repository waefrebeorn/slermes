"""twin for hermes_cli/web_deps.py:late."""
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
    PY_MODULE = "hermes_cli/web_deps.py"
    PY_FN = "late"
    C_FN = "late"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("ve_stub_mod")
        stub.plusone = lambda x: x + 1
        sys.modules["ve_stub_mod"] = stub
        proxy = self._fn("plusone", module="ve_stub_mod")
        return "%s:%s" % (proxy(41), proxy.__name__)


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
