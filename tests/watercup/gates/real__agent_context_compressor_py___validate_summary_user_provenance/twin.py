"""twin for agent/context_compressor.py:_validate_summary_user_provenance."""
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
    PY_FN = "_validate_summary_user_provenance"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.ContextCompressor):
            pass
        try:
            _Sub._validate_summary_user_provenance(fx.get("summary") or "", bool(fx.get("has_user_turn")))
            return "ok"
        except RuntimeError:
            return "raise"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
