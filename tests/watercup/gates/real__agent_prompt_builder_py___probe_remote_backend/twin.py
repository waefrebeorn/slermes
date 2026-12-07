"""twin for agent/prompt_builder.py:_probe_remote_backend."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/prompt_builder.py"
    PY_FN = "_probe_remote_backend"
    C_FN = "_probe_remote_backend"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("tools.context")
        stub.host_feature_enabled = lambda name: False
        saved = sys.modules.get("tools.context")
        try:
            sys.modules["tools.context"] = stub
            r = self._fn(fx.get("env_type") or "docker")
            return "None" if r is None else str(r)
        finally:
            if saved is None:
                sys.modules.pop("tools.context", None)
            else:
                sys.modules["tools.context"] = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
