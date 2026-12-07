"""twin for agent/conversation_compression.py:_refresh_agent_tool_definitions."""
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
    PY_FN = "_refresh_agent_tool_definitions"
    C_FN = "_refresh_agent_tool_definitions"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("tools.mcp_tool_agent")
        stub.refresh_agent_mcp_tools = lambda agent, content_aware=True: (["x"] if fx.get("added") else [])
        saved_m = sys.modules.get("tools.mcp_tool_agent")
        try:
            sys.modules["tools.mcp_tool_agent"] = stub
            return str(self._fn(types.SimpleNamespace()))
        finally:
            if saved_m is None:
                sys.modules.pop("tools.mcp_tool_agent", None)
            else:
                sys.modules["tools.mcp_tool_agent"] = saved_m

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
