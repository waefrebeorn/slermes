"""twin for hermes_cli/cli_commands_mixin.py:_print_session_diff."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/cli_commands_mixin.py"
    PY_FN = "_print_session_diff"
    C_FN = "_print_session_diff"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_print_session_diff" in vars(_v):
                owner_cls = _v
                break
        obj = object.__new__(owner_cls)
        obj._checkpoint_manager = lambda lines: None
        r = obj._print_session_diff(fx.get("cwd") or "/repo", bool(fx.get("stat_only", False)))
        return "returned" if r is None else "value"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
