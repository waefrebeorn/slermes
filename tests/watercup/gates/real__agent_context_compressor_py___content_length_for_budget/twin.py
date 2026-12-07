"""twin for agent/context_compressor.py:_content_length_for_budget."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/context_compressor.py"
    PY_FN = "_content_length_for_budget"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        stub = types.ModuleType("agent.image_token_cost")
        stub.current_image_token_cost = lambda: int(fx.get("image_cost") or 0)
        saved = sys.modules.get("agent.image_token_cost")
        try:
            sys.modules["agent.image_token_cost"] = stub
            return str(self._fn(fx.get("content")))
        finally:
            if saved is None:
                sys.modules.pop("agent.image_token_cost", None)
            else:
                sys.modules["agent.image_token_cost"] = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
