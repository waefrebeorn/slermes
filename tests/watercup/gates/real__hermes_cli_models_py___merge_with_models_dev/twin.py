"""twin for hermes_cli/models.py:_merge_with_models_dev."""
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
    PY_FN = "_merge_with_models_dev"
    C_FN = "_merge_with_models_dev"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("agent.models_dev")
        stub.list_agentic_models = lambda provider: fx.get("mdev") or []
        saved_md = sys.modules.get("agent.models_dev")
        try:
            sys.modules["agent.models_dev"] = stub
            r = self._fn(fx.get("provider") or "openai", fx.get("curated") or ["m1"])
            return ",".join(str(x) for x in r)
        finally:
            if saved_md is None:
                sys.modules.pop("agent.models_dev", None)
            else:
                sys.modules["agent.models_dev"] = saved_md

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
