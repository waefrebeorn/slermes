"""twin for hermes_cli/main.py:_is_tui_chat_launch."""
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
    PY_FN = "_is_tui_chat_launch"
    C_FN = "_is_tui_chat_launch"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import os as _os
        saved_bypass = mod._bypass_chat_launch
        saved_resolve = getattr(mod, "_resolve_use_tui", None)
        saved_env = _os.environ.get("HERMES_TUI")
        try:
            mod._bypass_chat_launch = lambda args: bool(fx.get("bypass"))
            if saved_resolve is not None:
                mod._resolve_use_tui = lambda args: bool(fx.get("resolve_use_tui"))
            if fx.get("env_tui"):
                _os.environ["HERMES_TUI"] = "1"
            else:
                _os.environ.pop("HERMES_TUI", None)
            args = types.SimpleNamespace(tui=bool(fx.get("tui_flag")), command=fx.get("command"))
            return "1" if self._fn(args) else "0"
        finally:
            mod._bypass_chat_launch = saved_bypass
            if saved_resolve is not None:
                mod._resolve_use_tui = saved_resolve
            if saved_env is None:
                _os.environ.pop("HERMES_TUI", None)
            else:
                _os.environ["HERMES_TUI"] = saved_env

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
