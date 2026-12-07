"""twin for agent/checkpoints/manager.py:_parse_shortstat."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/checkpoints/manager.py"
    PY_FN = "_parse_shortstat"
    C_FN = "_parse_shortstat"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_parse_shortstat" in vars(_v):
                owner_cls = _v
                break
        if owner_cls is None:
            return "noclass"
        entry = {}
        owner_cls._parse_shortstat(fx.get("stat_line") or " 3 files changed, 10 insertions(+), 2 deletions(-)", entry)
        return "%s|%s|%s" % (entry.get("files_changed"), entry.get("insertions"), entry.get("deletions"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
