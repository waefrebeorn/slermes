"""twin for agent/auxiliary_client.py:_call_fallback_candidate_sync."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "_call_fallback_candidate_sync"
    C_FN = "_call_fallback_candidate_sync"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        dest = types.SimpleNamespace(provider="fbprov", model="fm", api_mode="chat", base_url="https://x.example")
        rec_stub = types.ModuleType("agent.auxiliary_fallback_recovery")
        rec_stub.send_with_parameter_rungs = lambda fn, client, kw, task=None, provider=None, base_url=None: fn(client, kw)
        saved_rec = sys.modules.get("agent.auxiliary_fallback_recovery")
        saved = {k: getattr(mod, k, None) for k in ("_plan_fallback_candidate", "_candidate_classification_provider", "_fallback_candidate_ladder", "_drive_ladder")}
        try:
            sys.modules["agent.auxiliary_fallback_recovery"] = rec_stub
            if saved.get("_plan_fallback_candidate") is not None:
                mod._plan_fallback_candidate = lambda *a, **kw: (dest, {"model": "fm"}, lambda: None)
            if saved.get("_candidate_classification_provider") is not None:
                mod._candidate_classification_provider = lambda *a, **kw: "fbprov"
            if saved.get("_fallback_candidate_ladder") is not None:
                mod._fallback_candidate_ladder = lambda *a, **kw: []
            if saved.get("_drive_ladder") is not None:
                mod._drive_ladder = lambda steps, attempt: "fb-sentinel"
            r = self._fn(types.SimpleNamespace(), "fm", "label", task="compression", messages=[], temperature=None, max_tokens=None, tools=None, effective_timeout=30.0, effective_extra_body={}, reasoning_config=None)
            return str(r)
        finally:
            if saved_rec is None:
                sys.modules.pop("agent.auxiliary_fallback_recovery", None)
            else:
                sys.modules["agent.auxiliary_fallback_recovery"] = saved_rec
            for _k, _v in saved.items():
                if _v is not None:
                    setattr(mod, _k, _v)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
