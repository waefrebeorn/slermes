"""twin for agent/plugin_llm.py:_invoke_sync."""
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
    PY_FN = "_invoke_sync"
    C_FN = "_invoke_sync"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            TP = vars(mod).get("_TrustPolicy")
            def _caller(**kw):
                return (kw.get("provider_override") or "prov", "model-x", "resp-obj")
            obj = mod.make_plugin_llm_for_test(plugin_id="p1", policy=TP(plugin_id="p1"), sync_caller=_caller)
            r = obj._invoke_sync({"provider_override": "pin"})
            return "%s:%s:%s" % (r[0], r[1], r[2])
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
