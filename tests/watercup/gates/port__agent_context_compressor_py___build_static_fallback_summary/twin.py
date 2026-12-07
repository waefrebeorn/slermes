"""twin for agent/context_compressor.py:_build_static_fallback_summary."""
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
    PY_FN = "_build_static_fallback_summary"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.ContextCompressor):
            pass
        R = object.__new__(_Sub)
        R._previous_summary = fx.get("previous_summary") or ""
        R._fallback_anchors = lambda turns: dict(fx.get("anchors") or {})
        R._with_summary_prefix = classmethod(lambda cls, summary: "PFX|" + summary) if False else (lambda summary: "PFX|" + summary)
        R._augment_summary_lean = lambda summary, turns: summary
        turns = [{}] * int(fx.get("n_turns") or 0)
        return R._build_static_fallback_summary(turns, fx.get("reason"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
