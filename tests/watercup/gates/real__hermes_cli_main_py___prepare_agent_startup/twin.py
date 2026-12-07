"""twin for hermes_cli/main.py:_prepare_agent_startup."""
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
    PY_FN = "_prepare_agent_startup"
    C_FN = "_prepare_agent_startup"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import os as _os
        saved_bypass = mod._bypass_chat_launch
        saved_safe = getattr(mod, "_apply_safe_mode", None)
        saved_yolo = _os.environ.get("HERMES_YOLO_MODE")
        try:
            mod._bypass_chat_launch = lambda args: bool(fx.get("is_bypass"))
            if saved_safe is not None:
                mod._apply_safe_mode = lambda args: None
            _os.environ.pop("HERMES_YOLO_MODE", None)
            args = types.SimpleNamespace(yolo=bool(fx.get("yolo")), command=fx.get("command"))
            try:
                self._fn(args)
                state = "bypass" if fx.get("is_bypass") else "discover"
                return "%s|%s" % (state, _os.environ.get("HERMES_YOLO_MODE", "-"))
            except Exception as e:
                return "exc:%s" % type(e).__name__
        finally:
            mod._bypass_chat_launch = saved_bypass
            if saved_safe is not None:
                mod._apply_safe_mode = saved_safe
            if saved_yolo is None:
                _os.environ.pop("HERMES_YOLO_MODE", None)
            else:
                _os.environ["HERMES_YOLO_MODE"] = saved_yolo

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
