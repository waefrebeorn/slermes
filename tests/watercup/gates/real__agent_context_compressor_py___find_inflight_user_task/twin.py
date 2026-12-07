"""twin for agent/context_compressor.py:_find_inflight_user_task."""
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
    PY_FN = "_find_inflight_user_task"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.ContextCompressor):
            pass
        act = list(fx.get("actionable_flags") or [])
        realf = list(fx.get("real_flags") or [])
        merg = list(fx.get("merged_flags") or [])
        _Sub._is_actionable_user_turn = classmethod(lambda cls, m: bool(act[m.get("i")]) if isinstance(m, dict) and m.get("i") is not None else False)
        _Sub._has_merged_inflight_replay = classmethod(lambda cls, m: bool(merg[m.get("i")]) if isinstance(m, dict) and m.get("i") is not None else False)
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
            r = _Sub._find_inflight_user_task(msgs)
            return (r.get("content") if isinstance(r, dict) else "none") if r else "none"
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
