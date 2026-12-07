"""twin for agent/context_compressor.py:_stale_thinking_on_wire."""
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
    PY_FN = "_stale_thinking_on_wire"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.ContextCompressor):
            pass
        R = object.__new__(_Sub)
        route = list(fx.get("route") or [])
        for i, attr in enumerate(("api_mode", "provider", "model", "base_url")):
            setattr(R, attr, route[i] if i < len(route) else "")
        seen = []
        stub = types.ModuleType("agent.message_sanitization")
        def _fake(*args):
            seen.extend(str(a) for a in args)
            return bool(fx.get("result"))
        stub.stale_thinking_reaches_wire = _fake
        saved = sys.modules.get("agent.message_sanitization")
        try:
            sys.modules["agent.message_sanitization"] = stub
            r = R._stale_thinking_on_wire()
            return "%s|%s" % ("1" if r else "0", ",".join(seen))
        finally:
            if saved is None:
                sys.modules.pop("agent.message_sanitization", None)
            else:
                sys.modules["agent.message_sanitization"] = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
