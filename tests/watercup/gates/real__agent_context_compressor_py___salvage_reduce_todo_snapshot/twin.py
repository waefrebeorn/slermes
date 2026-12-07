"""twin for agent/context_compressor.py:_salvage_reduce_todo_snapshot."""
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
    PY_FN = "_salvage_reduce_todo_snapshot"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        stub = types.ModuleType("agent.conversation_compression")
        stub._PRUNED_SKILL_RELOAD_NOTICE_HEADER = "PRUNED-NOTICE-HDR"
        saved = sys.modules.get("agent.conversation_compression")
        try:
            sys.modules["agent.conversation_compression"] = stub
            out = [dict(m) for m in (fx.get("out") or [])]
            mod._salvage_reduce_todo_snapshot(out)
            return "|".join(str(m.get("content")) for m in out)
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
