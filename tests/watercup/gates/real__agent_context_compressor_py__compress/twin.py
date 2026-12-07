"""twin for agent/context_compressor.py:compress."""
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
    PY_FN = "compress"
    C_FN = "compress"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        obj = object.__new__(mod.ContextCompressor)
        stub = types.ModuleType("agent.conversation_compression")
        stub._raise_if_stale_attempt = lambda self_obj: None
        saved_cc = sys.modules.get("agent.conversation_compression")
        try:
            sys.modules["agent.conversation_compression"] = stub
            obj._begin_compress_attempt = lambda current_tokens, force: {}
            msgs = [dict(m) for m in (fx.get("messages") or [])]
            r = obj.compress(msgs)
            return str(len(r))
        finally:
            if saved_cc is None:
                sys.modules.pop("agent.conversation_compression", None)
            else:
                sys.modules["agent.conversation_compression"] = saved_cc

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
