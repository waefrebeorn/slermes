"""twin for agent/transports/codex.py:_xai_prefers_native_web_search."""
import io
import json
import logging
import os
import queue
import re
import sqlite3
import sys
import tempfile
import threading
import time
import types
from datetime import datetime, timedelta, timezone, UTC
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/transports/codex.py"
    PY_FN = "_xai_prefers_native_web_search"
    C_FN = "_xai_prefers_native_web_search"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            saved_reg = sys.modules.get("agent.web_search_registry")
            saved_tools = sys.modules.get("tools.web_tools")
            reg = types.ModuleType("agent.web_search_registry")
            reg.get_active_search_provider = lambda: types.SimpleNamespace(name="xai")
            tools_mod = types.ModuleType("tools.web_tools")
            tools_mod._get_search_backend = lambda: "tavily"
            try:
                sys.modules["agent.web_search_registry"] = reg
                sys.modules["tools.web_tools"] = tools_mod
                a = mod._xai_prefers_native_web_search()
                reg.get_active_search_provider = lambda: None
                b = mod._xai_prefers_native_web_search()
                return "%s:%s" % (a, b)
            finally:
                for _k, _v in (("agent.web_search_registry", saved_reg), ("tools.web_tools", saved_tools)):
                    if _v is None:
                        sys.modules.pop(_k, None)
                    else:
                        sys.modules[_k] = _v
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
