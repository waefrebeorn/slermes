"""twin for agent/conversation_compression.py:resolve_compression_fallback_route."""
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
    PY_FN = "resolve_compression_fallback_route"
    C_FN = "resolve_compression_fallback_route"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("agent.auxiliary_client")
        stub._get_auxiliary_task_config = lambda task: {"fallback_chain": fx.get("chain") or []}
        stub._fallback_entry_api_key = lambda entry: "key1"
        stub._coerce_positive_timeout = lambda v, default=None: v
        saved_aux = sys.modules.get("agent.auxiliary_client")
        try:
            sys.modules["agent.auxiliary_client"] = stub
            r = self._fn()
            if r is None:
                return "None"
            return "%s|%s" % (r.get("provider"), r.get("model"))
        finally:
            if saved_aux is None:
                sys.modules.pop("agent.auxiliary_client", None)
            else:
                sys.modules["agent.auxiliary_client"] = saved_aux

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
