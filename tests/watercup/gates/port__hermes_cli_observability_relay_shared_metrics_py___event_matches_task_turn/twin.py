"""twin for hermes_cli/observability/relay_shared_metrics.py:_event_matches_task_turn."""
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
    PY_MODULE = "hermes_cli/observability/relay_shared_metrics.py"
    PY_FN = "_event_matches_task_turn"
    C_FN = "_event_matches_task_turn"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_event_matches_task_turn" in vars(_v):
                owner_cls = _v
                break
        if owner_cls is None:
            return "noclass"
        task = types.SimpleNamespace(retired_turn_ids=set(), turn_ids=set())
        return str(owner_cls._event_matches_task_turn(task, {}))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
