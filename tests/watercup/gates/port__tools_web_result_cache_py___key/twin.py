"""twin for tools/web_result_cache.py:_key."""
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
    PY_FN = "_key"
    C_FN = "_key"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = vars(self._mod).get("SearchMemo")
        if owner_cls is None:
            return "noclass"
        return str(owner_cls._key(fx.get("provider") or "prov", fx.get("query") or " Hello  World ", fx.get("limit") or 15))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
