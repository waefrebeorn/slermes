"""twin for agent/models_dev.py:_override_to_catalog_shape."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/models_dev.py"
    PY_FN = "_override_to_catalog_shape"
    C_FN = "_override_to_catalog_shape"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        patch, vision = self._fn(fx.get("override") or {"context_window": 200, "supports_tools": True})
        lim = patch.get("limit") if isinstance(patch, dict) else {}
        return "%s|%s|%s" % (lim.get("context"), patch.get("tool_call"), vision)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
