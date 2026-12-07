"""twin for hermes_cli/plugins.py:get_slack_action_handlers."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/plugins.py"
    PY_FN = "get_slack_action_handlers"
    C_FN = "get_slack_action_handlers"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "get_slack_action_handlers" in vars(_v):
                owner_cls = _v
                break
        obj = object.__new__(owner_cls)
        obj._slack_action_handlers = [("act1", "cb", "plug1"), ("act2", "cb2", "plug2")]
        r = obj.get_slack_action_handlers()
        return ",".join(str(t[0]) for t in r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
