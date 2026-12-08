"""twin for agent/plugin_llm.py:acomplete_structured."""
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
import types
from datetime import datetime, timedelta, timezone, UTC
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/plugin_llm.py"
    PY_FN = "acomplete_structured"
    C_FN = "acomplete_structured"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            import asyncio as _asyncio
            mod = self._mod
            TP = vars(mod).get("_TrustPolicy")
            TextCls = vars(mod).get("PluginLlmTextInput")
            def _mkresp(content, model="model-y"):
                return types.SimpleNamespace(choices=[types.SimpleNamespace(message=types.SimpleNamespace(content=content))], usage={"prompt_tokens": 3, "completion_tokens": 2}, model=model)
            resp = _mkresp("{\"b\": 2}")
            async def _acaller(**kw):
                return ("prov-x", "model-y", resp)
            obj = mod.make_plugin_llm_for_test(plugin_id="p1", policy=TP(plugin_id="p1"), async_caller=_acaller)
            res = _asyncio.run(obj.acomplete_structured(instructions="Give data", input=[TextCls("x")], json_mode=True))
            return "%s:%s" % (res.content_type, res.parsed.get("b") if isinstance(res.parsed, dict) else res.parsed)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
