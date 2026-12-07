"""twin for agent/conversation_loop.py:_should_skip_model_call_for_reference_handoff."""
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
    PY_FN = "_should_skip_model_call_for_reference_handoff"
    C_FN = "_should_skip_model_call_for_reference_handoff"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("agent.context_compressor_handoff_drive")
        stub.reference_handoff_would_drive_next_model_call = lambda msgs: False
        saved_hd = sys.modules.get("agent.context_compressor_handoff_drive")
        had_fn = saved_hd is not None and hasattr(saved_hd, "reference_handoff_would_drive_next_model_call")
        saved_fn = getattr(saved_hd, "reference_handoff_would_drive_next_model_call", None) if had_fn else None
        try:
            if saved_hd is None:
                sys.modules["agent.context_compressor_handoff_drive"] = stub
            elif had_fn:
                saved_hd.reference_handoff_would_drive_next_model_call = stub.reference_handoff_would_drive_next_model_call
            return str(self._fn(fx.get("messages") or [], fx.get("user_message") or "ask"))
        finally:
            if saved_hd is None:
                sys.modules.pop("agent.context_compressor_handoff_drive", None)
            elif had_fn:
                saved_hd.reference_handoff_would_drive_next_model_call = saved_fn

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
