"""twin for agent/plugin_llm.py:_invoke_async."""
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
    PY_FN = "_invoke_async"
    C_FN = "_invoke_async"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            import asyncio as _asyncio
            mod = self._mod
            TP = vars(mod).get("_TrustPolicy")
            async def _acaller(**kw):
                return ("aprov", "amodel", "aresp")
            obj = mod.make_plugin_llm_for_test(plugin_id="p1", policy=TP(plugin_id="p1"), async_caller=_acaller)
            r = _asyncio.run(obj._invoke_async({"provider_override": None}))
            return "%s:%s:%s" % (r[0], r[1], r[2])
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
