"""twin for hermes_cli/models.py:_nous_recommended_disk_path."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/models.py"
    PY_FN = "_nous_recommended_disk_path"
    C_FN = "_nous_recommended_disk_path"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import tempfile as _tf
        td = Path(_tf.mkdtemp())
        stub = types.ModuleType("hermes_constants")
        stub.get_hermes_home = lambda: td
        saved_const = sys.modules.get("hermes_constants")
        try:
            sys.modules["hermes_constants"] = stub
            r = self._fn()
            s = str(r).replace("\\", "/")
            return "ok" if s.endswith("cache/nous_recommended_cache.json") else "other:%s" % s
        finally:
            if saved_const is None:
                sys.modules.pop("hermes_constants", None)
            else:
                sys.modules["hermes_constants"] = saved_const

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
