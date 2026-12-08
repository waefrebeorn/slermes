"""twin for agent/plugin_llm.py:make_plugin_llm_for_test."""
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
    PY_FN = "make_plugin_llm_for_test"
    C_FN = "make_plugin_llm_for_test"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            TP = vars(mod).get("_TrustPolicy")
            obj = mod.make_plugin_llm_for_test(plugin_id="p9", policy=TP(plugin_id="p9"))
            return "%s:%s" % (type(obj).__name__, obj._plugin_id)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
