"""twin for gateway/pairing.py:_is_rate_limited."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/pairing.py"
    PY_FN = "_is_rate_limited"
    C_FN = "_is_rate_limited"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_is_rate_limited" in vars(_v):
                owner_cls = _v
                break
        if owner_cls is None:
            return "noclass"
        mod = self._mod
        saved_aliases = getattr(mod, "_user_id_aliases", None)
        obj = object.__new__(owner_cls)
        obj._limits = lambda: {}
        try:
            if saved_aliases is not None:
                mod._user_id_aliases = lambda platform, user_id: [user_id]
            return str(obj._is_rate_limited(fx.get("platform") or "telegram", fx.get("user_id") or "u1"))
        finally:
            if saved_aliases is not None:
                mod._user_id_aliases = saved_aliases

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
