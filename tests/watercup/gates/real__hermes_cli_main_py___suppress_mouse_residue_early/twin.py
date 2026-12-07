"""twin for hermes_cli/main.py:_suppress_mouse_residue_early."""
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
    PY_FN = "_suppress_mouse_residue_early"
    C_FN = "_suppress_mouse_residue_early"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import os as _os
        saved_env = _os.environ.get("HERMES_TUI_NO_EARLY_DISABLE")
        saved_wants = mod._wants_tui_early
        saved_isatty = _os.isatty
        saved_write = _os.write
        written = []
        try:
            if fx.get("disabled_env"):
                _os.environ["HERMES_TUI_NO_EARLY_DISABLE"] = "1"
            else:
                _os.environ.pop("HERMES_TUI_NO_EARLY_DISABLE", None)
            mod._wants_tui_early = lambda argv=None: bool(fx.get("wants_tui"))
            _os.isatty = lambda fd: bool(fx.get("stdout_tty"))
            _os.write = lambda fd, data: written.append(len(data)) or len(data)
            self._fn()
            return str(written[0]) if written else "0"
        finally:
            if saved_env is None:
                _os.environ.pop("HERMES_TUI_NO_EARLY_DISABLE", None)
            else:
                _os.environ["HERMES_TUI_NO_EARLY_DISABLE"] = saved_env
            mod._wants_tui_early = saved_wants
            _os.isatty = saved_isatty
            _os.write = saved_write

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
