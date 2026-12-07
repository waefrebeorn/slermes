"""twin for agent/conversation_loop.py:_nous_entitlement_message."""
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
    PY_FN = "_nous_entitlement_message"
    C_FN = "_nous_entitlement_message"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("hermes_cli.nous_account")
        stub.get_nous_portal_account_info = lambda force_fresh=False: {}
        stub.format_usage_window_block_guidance = lambda info: None
        stub.format_nous_portal_entitlement_message = lambda *a, **kw: "ent-msg"
        saved_na = sys.modules.get("hermes_cli.nous_account")
        try:
            sys.modules["hermes_cli.nous_account"] = stub
            return str(self._fn(fx.get("capability") or "model access"))
        finally:
            if saved_na is None:
                sys.modules.pop("hermes_cli.nous_account", None)
            else:
                sys.modules["hermes_cli.nous_account"] = saved_na

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
