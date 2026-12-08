"""twin for hermes_cli/web_deps.py:__init__."""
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
    PY_FN = "__init__"
    C_FN = "__init__"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        cls = vars(self._mod).get("LateState")
        if cls is None:
            return "noclass"
        obj = cls("STATE", module="ve_stub_mod")
        return "%s:%s" % (object.__getattribute__(obj, "_name"), object.__getattribute__(obj, "_module"))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
