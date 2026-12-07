"""twin for tools/registry.py:get_registered_toolset_aliases."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "tools/registry.py"
    PY_FN = "get_registered_toolset_aliases"
    C_FN = "get_registered_toolset_aliases"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "get_registered_toolset_aliases" in vars(_v):
                owner_cls = _v
                break
        obj = object.__new__(owner_cls)
        import threading as _th
        obj._lock = _th.RLock()
        obj._toolset_aliases = {"al": "ts"}
        obj._tools = {}
        r = obj.get_registered_toolset_aliases()
        return ",".join("%s=%s" % (k, r[k]) for k in sorted(r.keys())) if isinstance(r, dict) else str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
