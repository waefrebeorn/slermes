"""twin for hermes_cli/main.py:_try_fast_chat_launch."""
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
    PY_FN = "_try_fast_chat_launch"
    C_FN = "_try_fast_chat_launch"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import os as _os
        saved_env = _os.environ.get("HERMES_DISABLE_FAST_CHAT_LAUNCH")
        saved_argv = sys.argv
        try:
            if fx.get("disable_env"):
                _os.environ["HERMES_DISABLE_FAST_CHAT_LAUNCH"] = "1"
            else:
                _os.environ.pop("HERMES_DISABLE_FAST_CHAT_LAUNCH", None)
            sys.argv = ["hermes"] + list(fx.get("argv") or [])
            r = self._fn()
            if fx.get("disable_env"):
                return "False|disable"
            if fx.get("has_help"):
                return "False|help"
            return "other"
        finally:
            if saved_env is None:
                _os.environ.pop("HERMES_DISABLE_FAST_CHAT_LAUNCH", None)
            else:
                _os.environ["HERMES_DISABLE_FAST_CHAT_LAUNCH"] = saved_env
            sys.argv = saved_argv

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
