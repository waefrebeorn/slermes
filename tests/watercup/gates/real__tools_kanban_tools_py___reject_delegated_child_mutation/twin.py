"""twin for tools/kanban_tools.py:_reject_delegated_child_mutation."""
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
    PY_MODULE = "tools/kanban_tools.py"
    PY_FN = "_reject_delegated_child_mutation"
    C_FN = "_reject_delegated_child_mutation"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        for _k in list(os.environ):
            if _k.startswith("HERMES_KANBAN"):
                os.environ.pop(_k, None)
        try:
            r = self._fn("kanban_complete")
            return "returned" if r is None else "value"
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
