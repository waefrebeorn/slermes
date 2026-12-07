"""twin for gateway/relay/adapter.py:_note_prompt_resolved."""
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
    PY_FN = "_note_prompt_resolved"
    C_FN = "_note_prompt_resolved"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.RelayAdapter):
            pass
        import time as _time
        R = object.__new__(_Sub)
        R._resolved_prompts = dict(fx.get("resolved") or {})
        saved_cap = getattr(mod, "_RESOLVED_PROMPT_MEMORY", None)
        saved_time = _time.time
        try:
            if saved_cap is not None:
                mod._RESOLVED_PROMPT_MEMORY = int(fx.get("cap") or 2)
            _time.time = lambda: 1000.0
            R._note_prompt_resolved(fx.get("prompt_id") or "")
            return ",".join(R._resolved_prompts.keys()) or "none"
        finally:
            _time.time = saved_time
            if saved_cap is not None:
                mod._RESOLVED_PROMPT_MEMORY = saved_cap

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
