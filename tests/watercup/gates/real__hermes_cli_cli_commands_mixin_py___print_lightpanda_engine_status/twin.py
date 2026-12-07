"""twin for hermes_cli/cli_commands_mixin.py:_print_lightpanda_engine_status."""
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
    PY_FN = "_print_lightpanda_engine_status"
    C_FN = "_print_lightpanda_engine_status"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        seq = [True, (True, "reason-x")]
        saved_probe = getattr(mod, "_probe", None)
        import io as _io, contextlib as _cl
        _buf = _io.StringIO()
        try:
            if saved_probe is not None:
                mod._probe = lambda *a, **kw: seq.pop(0) if seq else None
            with _cl.redirect_stdout(_buf):
                self._fn(*[]) if False else mod._print_lightpanda_engine_status()
            return "printed" if _buf.getvalue().strip() else "silent"
        finally:
            if saved_probe is not None:
                mod._probe = saved_probe

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
