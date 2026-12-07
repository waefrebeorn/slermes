"""twin for agent/context_compressor.py:_latest_user_task_snapshot."""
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
    PY_FN = "_latest_user_task_snapshot"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        realf = list(fx.get("real_flags") or [])
        stub = types.ModuleType("agent.conversation_compression")
        stub._is_real_user_message = lambda m: bool(realf[m.get("i")]) if isinstance(m, dict) and m.get("i") is not None else False
        saved = sys.modules.get("agent.conversation_compression")
        try:
            sys.modules["agent.conversation_compression"] = stub
            msgs = []
            for i, m in enumerate(fx.get("messages") or []):
                mm = dict(m)
                mm["i"] = i
                msgs.append(mm)
            r = mod.ContextCompressor._latest_user_task_snapshot(msgs)
            return r if r else ""
        finally:
            if saved is None:
                sys.modules.pop("agent.conversation_compression", None)
            else:
                sys.modules["agent.conversation_compression"] = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
