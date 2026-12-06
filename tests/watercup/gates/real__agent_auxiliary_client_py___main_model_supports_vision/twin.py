"""twin for agent/auxiliary_client.py:_main_model_supports_vision."""
import json
import sys
import tempfile
import time as _time_mod
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "_main_model_supports_vision"
    C_FN = "auxc_main_model_supports_vision"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import agent.image_routing as _ir
        _table = {("deepseek", "deepseek-chat"): False, ("openai", "gpt-4o"): True, ("openai", "gpt-oss-20b"): False}
        saved = _ir._lookup_supports_vision
        try:
            _ir._lookup_supports_vision = lambda prov, model, cfg=None, **kw: _table.get((prov, model))
            return "1" if self._fn(fx.get("p"), fx.get("m")) else "0"
        finally:
            _ir._lookup_supports_vision = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
