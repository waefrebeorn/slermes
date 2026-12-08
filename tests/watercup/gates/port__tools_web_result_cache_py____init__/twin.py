"""twin for tools/web_result_cache.py:__init__."""
import importlib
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
    PY_MODULE = "tools/web_result_cache.py"
    PY_FN = "__init__"
    C_FN = "__init__"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = vars(self._mod).get("SearchMemo")
        if owner_cls is None:
            return "noclass"
        obj = owner_cls()
        return "%s:%d" % (type(obj._store).__name__, len(obj._store))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
