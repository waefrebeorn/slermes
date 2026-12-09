"""twin for agent/background_review.py:_resolve_review_runtime."""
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
    PY_FN = "_resolve_review_runtime"
    C_FN = "_resolve_review_runtime"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        # Strengthened: the generated twin fixed the agent and
        # rendered truncated JSON. Materialize the agent from
        # the fixture and render a field projection instead.
        adict = fx.get("agent") if isinstance(fx.get("agent"), dict) else {}
        agent = types.SimpleNamespace(
            provider=adict.get("provider", "p"),
            model=adict.get("model", "m"),
            _credential_pool=object() if adict.get("pool") else None,
            request_overrides=adict.get("request_overrides") or {},
        )
        agent._current_main_runtime = lambda: dict(adict.get("runtime") or {})
        if "max_tokens" in adict:
            agent.max_tokens = adict.get("max_tokens")
        if "acp_command" in adict:
            agent.acp_command = adict.get("acp_command")
        if "acp_args" in adict:
            agent.acp_args = adict.get("acp_args")
        try:
            r = self._fn(agent, fx.get("task_cfg") or {})
        except Exception as exc:
            return "exc:%s" % type(exc).__name__
        ov = r.get("request_overrides") or {}
        return ("provider=%s|model=%s|api_key=%s|base_url=%s|api_mode=%s|pool=%s|ov=%s|max_tokens=%s|command=%s|args=%s|routed=%s" % (
            r.get("provider"), r.get("model"), r.get("api_key"), r.get("base_url"),
            r.get("api_mode"),
            "obj" if r.get("credential_pool") is not None else "None",
            ",".join(sorted(ov.keys())) if isinstance(ov, dict) else "?",
            r.get("max_tokens"), r.get("command"),
            ",".join(str(a) for a in (r.get("args") or [])), r.get("routed")))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
