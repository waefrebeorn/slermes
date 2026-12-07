"""twin for agent/conversation_loop.py:_peel_moa_guidance."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/conversation_loop.py"
    PY_FN = "_peel_moa_guidance"
    C_FN = "_peel_moa_guidance"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("agent.moa_loop")
        stub.peel_reference_guidance = lambda msgs, guidance: fx.get("peeled") or [{"role": "user", "content": "hi"}]
        saved_ml = sys.modules.get("agent.moa_loop")
        try:
            if saved_ml is not None:
                _saved_fn = getattr(saved_ml, "peel_reference_guidance", None)
                saved_ml.peel_reference_guidance = stub.peel_reference_guidance
            else:
                sys.modules["agent.moa_loop"] = stub
                _saved_fn = None
            r = self._fn(fx.get("messages") or [], fx.get("guidance"))
            return "count:%d" % len(r)
        finally:
            if saved_ml is None:
                sys.modules.pop("agent.moa_loop", None)
            elif _saved_fn is not None:
                saved_ml.peel_reference_guidance = _saved_fn

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
