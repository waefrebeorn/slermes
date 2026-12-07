"""twin for hermes_cli/main.py:_wants_tui_early."""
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
    PY_FN = "_wants_tui_early"
    C_FN = "_wants_tui_early"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import os as _os, sys as _sys
        saved_env = _os.environ.get("HERMES_TUI")
        saved_cfg = getattr(mod, "_config_default_interface_early", None)
        saved_stdin = _sys.stdin
        saved_stdout = _sys.stdout
        class _FakeStream:
            def __init__(self, tty):
                self._tty = tty
            def isatty(self):
                return self._tty
        try:
            if fx.get("env_tui"):
                _os.environ["HERMES_TUI"] = "1"
            else:
                _os.environ.pop("HERMES_TUI", None)
            if saved_cfg is not None:
                mod._config_default_interface_early = lambda: "tui" if fx.get("config_tui") else "cli"
            _sys.stdin = _FakeStream(bool(fx.get("stdin_tty")))
            _sys.stdout = _FakeStream(bool(fx.get("stdout_tty")))
            r = self._fn(list(fx.get("argv") or []))
            return "1" if r else "0"
        finally:
            if saved_env is None:
                _os.environ.pop("HERMES_TUI", None)
            else:
                _os.environ["HERMES_TUI"] = saved_env
            if saved_cfg is not None:
                mod._config_default_interface_early = saved_cfg
            _sys.stdin = saved_stdin
            _sys.stdout = saved_stdout

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
