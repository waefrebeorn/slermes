"""twin for hermes_cli/models.py:_fetch_deepinfra_models_by_tag."""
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
    PY_FN = "_fetch_deepinfra_models_by_tag"
    C_FN = "_fetch_deepinfra_models_by_tag"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "_fetch_deepinfra_catalog", None)
        items = fx.get("items") or [{"id": "a", "metadata": {"tags": ["chat"]}}, {"id": "b", "metadata": {"tags": ["embed"]}}]
        try:
            if saved is not None:
                mod._fetch_deepinfra_catalog = lambda timeout=5.0, force_refresh=False: items
            r = self._fn(fx.get("tag") or "chat")
            return ",".join(str(x.get("id")) for x in r) if isinstance(r, list) else str(r)
        finally:
            if saved is not None:
                mod._fetch_deepinfra_catalog = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
