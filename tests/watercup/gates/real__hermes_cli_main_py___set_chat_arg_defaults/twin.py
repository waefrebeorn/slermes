"""twin for hermes_cli/main.py:_set_chat_arg_defaults."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/main.py"
    PY_FN = "_set_chat_arg_defaults"
    C_FN = "_set_chat_arg_defaults"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        args = types.SimpleNamespace()
        for k, v in (fx.get("args_in") or {}).items():
            setattr(args, k, v)
        self._fn(args)
        return "source:%s" % (getattr(args, "source", None) or "none")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
