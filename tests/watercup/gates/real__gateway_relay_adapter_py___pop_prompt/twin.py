"""twin for gateway/relay/adapter.py:_pop_prompt."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/relay/adapter.py"
    PY_FN = "_pop_prompt"
    C_FN = "_pop_prompt"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.RelayAdapter):
            pass
        import time as _time
        R = object.__new__(_Sub)
        R._pending_prompts = {k: dict(v) for k, v in (fx.get("pending") or {}).items()}
        saved_time = _time.time
        try:
            _time.time = lambda: float(fx.get("now") or 0)
            r = R._pop_prompt(fx.get("prompt_id") or "")
            label = r.get("label") if isinstance(r, dict) else None
            return "%s|%d" % (label if label else "none", len(R._pending_prompts))
        finally:
            _time.time = saved_time

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
