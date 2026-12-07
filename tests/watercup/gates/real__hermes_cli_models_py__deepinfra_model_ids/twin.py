"""twin for hermes_cli/models.py:deepinfra_model_ids."""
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
    PY_FN = "deepinfra_model_ids"
    C_FN = "deepinfra_model_ids"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "_fetch_deepinfra_models_by_tag", None)
        try:
            if saved is not None:
                mod._fetch_deepinfra_models_by_tag = lambda tag, force_refresh=False: fx.get("items") or [{"id": "m1"}]
            r = self._fn(fx.get("tag") or "chat")
            return ",".join(str(x) for x in r)
        finally:
            if saved is not None:
                mod._fetch_deepinfra_models_by_tag = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
