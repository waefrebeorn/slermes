"""twin for hermes_cli/tools_config.py:_configure_shared_metrics_interactive."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/tools_config.py"
    PY_FN = "_configure_shared_metrics_interactive"
    C_FN = "_configure_shared_metrics_interactive"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        stub = types.ModuleType("hermes_cli.setup")
        stub.setup_telemetry = lambda config: None
        saved_setup = sys.modules.get("hermes_cli.setup")
        saved_state = getattr(mod, "_shared_metrics_state", None)
        saved_save = getattr(mod, "save_config", None)
        try:
            sys.modules["hermes_cli.setup"] = stub
            if saved_state is not None:
                mod._shared_metrics_state = lambda config: "s"
            if saved_save is not None:
                mod.save_config = lambda config: None
            r = self._fn({})
            return "returned" if r is None else "value"
        finally:
            if saved_setup is None:
                sys.modules.pop("hermes_cli.setup", None)
            else:
                sys.modules["hermes_cli.setup"] = saved_setup
            if saved_state is not None:
                mod._shared_metrics_state = saved_state
            if saved_save is not None:
                mod.save_config = saved_save

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
