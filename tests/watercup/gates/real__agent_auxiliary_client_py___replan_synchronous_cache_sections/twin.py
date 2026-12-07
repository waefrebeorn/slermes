"""twin for agent/auxiliary_client.py:_replan_synchronous_cache_sections."""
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
    PY_FN = "_replan_synchronous_cache_sections"
    C_FN = "_replan_synchronous_cache_sections"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        calls = []
        rh = types.ModuleType("agent.agent_runtime_helpers")
        rh.configured_cache_ttl = lambda: "1h"
        def _plan(messages, tools, provider="", base_url="", api_mode="", model="", cache_ttl=None, cache_disabled=None):
            calls.append((provider, cache_ttl, cache_disabled))
            return (messages, tools)
        rh.plan_cache_sections_for_destination = _plan
        pc = types.ModuleType("agent.prompt_caching")
        pc.is_one_shot_request = lambda messages, tools: False
        saved_rh = sys.modules.get("agent.agent_runtime_helpers")
        saved_pc = sys.modules.get("agent.prompt_caching")
        try:
            sys.modules["agent.agent_runtime_helpers"] = rh
            sys.modules["agent.prompt_caching"] = pc
            dest = types.SimpleNamespace(provider="openai", base_url="https://x", api_mode="chat", model="m1")
            msgs, tools = self._fn([{"role": "user", "content": "x"}], [], destination=dest)
            return "%s|%s|%s" % (calls[0][0], calls[0][1], calls[0][2])
        finally:
            if saved_rh is None:
                sys.modules.pop("agent.agent_runtime_helpers", None)
            else:
                sys.modules["agent.agent_runtime_helpers"] = saved_rh
            if saved_pc is None:
                sys.modules.pop("agent.prompt_caching", None)
            else:
                sys.modules["agent.prompt_caching"] = saved_pc

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
