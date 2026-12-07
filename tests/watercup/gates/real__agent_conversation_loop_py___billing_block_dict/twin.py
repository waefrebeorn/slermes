"""twin for agent/conversation_loop.py:_billing_block_dict."""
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
    PY_FN = "_billing_block_dict"
    C_FN = "_billing_block_dict"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("agent.billing_links")
        def _boom(**kw):
            raise RuntimeError("no links")
        stub.build_billing_block = _boom
        saved_bl = sys.modules.get("agent.billing_links")
        try:
            sys.modules["agent.billing_links"] = stub
            r = self._fn(fx.get("provider") or "p1", fx.get("base_url") or "https://x.example", fx.get("model") or "m1")
            return "None" if r is None else str(r)
        finally:
            if saved_bl is None:
                sys.modules.pop("agent.billing_links", None)
            else:
                sys.modules["agent.billing_links"] = saved_bl

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
