"""twin for hermes_cli/main.py:_resolve_continue_arg."""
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
    PY_FN = "_resolve_continue_arg"
    C_FN = "_resolve_continue_arg"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = mod._resolve_session_by_name_or_id
        try:
            if fx.get("continue_val"):
                mod._resolve_session_by_name_or_id = lambda name: fx.get("resolved")
            args = types.SimpleNamespace(continue_last=fx.get("continue_val"), resume=fx.get("resume"))
            try:
                self._fn(args, use_tui=bool(fx.get("use_tui")))
                return "resume:%s" % args.resume if getattr(args, "resume", None) else "none"
            except SystemExit as e:
                return "exit:%s" % e.code
        finally:
            mod._resolve_session_by_name_or_id = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
