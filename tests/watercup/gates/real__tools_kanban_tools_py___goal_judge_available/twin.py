"""twin for tools/kanban_tools.py:_goal_judge_available."""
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
    PY_FN = "_goal_judge_available"
    C_FN = "_goal_judge_available"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        saved = None
        present = False
        try:
            import agent.auxiliary_client as _ac
            saved = _ac.get_text_auxiliary_client
            present = True
            _ac.get_text_auxiliary_client = lambda task: (None, None)
        except Exception:
            pass
        try:
            return str(self._fn())
        finally:
            if present:
                _ac.get_text_auxiliary_client = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
