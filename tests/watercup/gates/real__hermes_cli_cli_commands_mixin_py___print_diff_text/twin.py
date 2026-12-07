"""twin for hermes_cli/cli_commands_mixin.py:_print_diff_text."""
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
    PY_FN = "_print_diff_text"
    C_FN = "_print_diff_text"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_print_diff_text" in vars(_v):
                owner_cls = _v
                break
        import io as _io, contextlib as _cl
        _buf = _io.StringIO()
        obj = object.__new__(owner_cls)
        obj.console = None
        with _cl.redirect_stdout(_buf):
            obj._print_diff_text(fx.get("text") or "diff-text-here")
        return "printed" if "diff-text-here" in _buf.getvalue() else "other:%s" % _buf.getvalue()[:40]

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
