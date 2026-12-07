"""twin for cli.py:_show_tool_availability_warnings."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "cli.py"
    PY_FN = "_show_tool_availability_warnings"
    C_FN = "_show_tool_availability_warnings"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_show_tool_availability_warnings" in vars(_v):
                owner_cls = _v
                break
        obj = object.__new__(owner_cls)
        try:
            r = obj._show_tool_availability_warnings()
            return "returned" if r is None else str(r)[:40]
        except Exception as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
