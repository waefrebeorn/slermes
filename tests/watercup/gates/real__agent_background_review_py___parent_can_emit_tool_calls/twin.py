"""twin for agent/background_review.py:_parent_can_emit_tool_calls."""
import json
import os
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/background_review.py"
    PY_FN = "_parent_can_emit_tool_calls"
    C_FN = "_parent_can_emit_tool_calls"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        # Strengthened: the generated twin passed an empty
        # SimpleNamespace, collapsing every input to True.
        # Materialize client (instance attrs) and client_class
        # (class attrs) from the fixture instead.
        client = None
        if "client" in fx and fx.get("client") is not None:
            cdict = fx.get("client") if isinstance(fx.get("client"), dict) else {}
            if "client_class" in fx and isinstance(fx.get("client_class"), dict):
                cls = type("ClientCls", (), dict(fx.get("client_class")))
                client = object.__new__(cls)
                for k, v in cdict.items():
                    setattr(client, k, v)
            else:
                client = types.SimpleNamespace(**cdict)
        agent = types.SimpleNamespace(client=client)
        try:
            r = self._fn(agent)
            return str(r)
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
