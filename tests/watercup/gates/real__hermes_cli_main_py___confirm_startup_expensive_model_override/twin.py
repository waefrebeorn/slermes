"""twin for hermes_cli/main.py:_confirm_startup_expensive_model_override."""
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
    PY_FN = "_confirm_startup_expensive_model_override"
    C_FN = "_confirm_startup_expensive_model_override"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        cfg_stub = types.ModuleType("hermes_cli.config")
        cfg_stub.load_config = lambda: dict(fx.get("config") or {})
        guard_stub = types.ModuleType("hermes_cli.model_selection_guards")
        guard_stub.selection_warnings = lambda *a, **kw: [None] * int(fx.get("warnings_count") or 0)
        guard_stub.combined_message = lambda warns: "warn"
        saved_c = sys.modules.get("hermes_cli.config")
        saved_g = sys.modules.get("hermes_cli.model_selection_guards")
        try:
            sys.modules["hermes_cli.config"] = cfg_stub
            sys.modules["hermes_cli.model_selection_guards"] = guard_stub
            args = types.SimpleNamespace(model=fx.get("model"), provider=fx.get("provider"))
            self._fn(args)
            if not fx.get("model") and not fx.get("provider"):
                return "ok|skip"
            return "ok|checked:%s" % (fx.get("warnings_count") or 0)
        finally:
            if saved_c is None:
                sys.modules.pop("hermes_cli.config", None)
            else:
                sys.modules["hermes_cli.config"] = saved_c
            if saved_g is None:
                sys.modules.pop("hermes_cli.model_selection_guards", None)
            else:
                sys.modules["hermes_cli.model_selection_guards"] = saved_g

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
