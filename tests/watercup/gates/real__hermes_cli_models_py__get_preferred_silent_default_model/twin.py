"""twin for hermes_cli/models.py:get_preferred_silent_default_model."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/models.py"
    PY_FN = "get_preferred_silent_default_model"
    C_FN = "get_preferred_silent_default_model"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("hermes_cli.model_catalog")
        stub.get_default_model_from_cache = lambda provider: fx.get("labeled")
        saved_mc = sys.modules.get("hermes_cli.model_catalog")
        try:
            sys.modules["hermes_cli.model_catalog"] = stub
            return str(self._fn(fx.get("provider") or "openrouter"))
        finally:
            if saved_mc is None:
                sys.modules.pop("hermes_cli.model_catalog", None)
            else:
                sys.modules["hermes_cli.model_catalog"] = saved_mc

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
