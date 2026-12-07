"""twin for agent/conversation_compression.py:_notify_context_engine_compression_complete."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/conversation_compression.py"
    PY_FN = "_notify_context_engine_compression_complete"
    C_FN = "_notify_context_engine_compression_complete"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        relay_stub = types.ModuleType("agent.relay_runtime")
        relay_calls = []
        class _Coord:
            def notify_session_compacted(self, **kw):
                relay_calls.append(kw)
        relay_stub.SESSION_COORDINATOR = _Coord()
        relay_stub.current_profile_key = lambda: "prof1"
        saved_relay = sys.modules.get("agent.relay_runtime")
        calls = []
        comp = types.SimpleNamespace(on_session_start=lambda sid, **kw: calls.append((sid, kw.get("boundary_reason"))))
        agent = types.SimpleNamespace(context_compressor=comp, platform=None, _gateway_session_key=None)
        saved_m = getattr(self._mod, "_hand_off_metrics_segment", None)
        try:
            sys.modules["agent.relay_runtime"] = relay_stub
            if saved_m is not None:
                self._mod._hand_off_metrics_segment = lambda a, b: None
            r = self._fn(agent, new_session_id="new1", old_session_id="old1")
            return "%s|%s" % (r, calls[0][0] if calls else "none")
        finally:
            if saved_relay is None:
                sys.modules.pop("agent.relay_runtime", None)
            else:
                sys.modules["agent.relay_runtime"] = saved_relay
            if saved_m is not None:
                self._mod._hand_off_metrics_segment = saved_m

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
