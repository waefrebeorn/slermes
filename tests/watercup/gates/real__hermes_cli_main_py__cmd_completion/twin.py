"""twin for hermes_cli/main.py:cmd_completion."""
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
    PY_FN = "cmd_completion"
    C_FN = "cmd_completion"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("hermes_cli.completion")
        stub.generate_bash = lambda parser=None: "bash-script"
        stub.generate_zsh = lambda parser=None: "zsh-script"
        stub.generate_fish = lambda parser=None: "fish-script"
        saved_c = sys.modules.get("hermes_cli.completion")
        import io as _io, contextlib as _cl
        saved_pkg_attr = getattr(self._mod, "completion", None)
        _buf = _io.StringIO()
        try:
            sys.modules["hermes_cli.completion"] = stub
            args = types.SimpleNamespace(shell=fx.get("shell"))
            with _cl.redirect_stdout(_buf):
                self._fn(args)
            out = _buf.getvalue().strip()
            return "gen:%s" % out.split("-")[0]
        finally:
            if saved_c is None:
                sys.modules.pop("hermes_cli.completion", None)
            else:
                sys.modules["hermes_cli.completion"] = saved_c

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
