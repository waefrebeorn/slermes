"""twin for hermes_cli/models.py:get_curated_nous_model_ids."""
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
    PY_FN = "get_curated_nous_model_ids"
    C_FN = "get_curated_nous_model_ids"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("hermes_cli.model_catalog")
        stub.get_curated_nous_models = lambda: fx.get("remote") or ["m1"]
        saved_mc = sys.modules.get("hermes_cli.model_catalog")
        try:
            sys.modules["hermes_cli.model_catalog"] = stub
            return ",".join(str(x) for x in self._fn())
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
