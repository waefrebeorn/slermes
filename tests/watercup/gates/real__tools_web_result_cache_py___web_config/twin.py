"""twin for tools/web_result_cache.py:_web_config."""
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
    PY_FN = "_web_config"
    C_FN = "_web_config"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        wt = importlib.import_module("tools.web_tools")
        wt._load_web_config = lambda: {"cache_enabled": True, "k": 1}
        return str(self._fn())


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
