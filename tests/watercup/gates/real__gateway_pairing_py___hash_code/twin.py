"""twin for gateway/pairing.py:_hash_code."""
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
    PY_FN = "_hash_code"
    C_FN = "_hash_code"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_hash_code" in vars(_v):
                owner_cls = _v
                break
        if owner_cls is None:
            return "noclass"
        r = owner_cls._hash_code(fx.get("code") or "abc", b"salt")
        return "len:%d" % len(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
