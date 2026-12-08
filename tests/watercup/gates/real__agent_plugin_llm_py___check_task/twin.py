"""twin for agent/plugin_llm.py:_check_task."""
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
    PY_FN = "_check_task"
    C_FN = "_check_task"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            TP = vars(mod).get("_TrustPolicy")
            orig_own = mod._resolve_task_ownership
            try:
                mod._resolve_task_ownership = lambda pid: (frozenset({"mine"}), frozenset({"builtin1"}))
                pol = TP(plugin_id="p1")
                a = mod._check_task(pol, plugin_id="p1", requested_task=None)
                b = mod._check_task(pol, plugin_id="p1", requested_task="auto")
                c = mod._check_task(pol, plugin_id="p1", requested_task="mine")
                err1 = "none"
                try:
                    mod._check_task(pol, plugin_id="p1", requested_task="builtin1")
                except Exception as exc:
                    err1 = type(exc).__name__
                pol2 = TP(plugin_id="p1", allow_task_override=True)
                d = mod._check_task(pol2, plugin_id="p1", requested_task="builtin1")
                err2 = "none"
                try:
                    mod._check_task(pol, plugin_id="p1", requested_task="unknown-task")
                except Exception as exc:
                    err2 = type(exc).__name__
                return "%s|%s|%s|%s|%s|%s|%s" % (a, b, c, err1, d, err2, pol.plugin_id)
            finally:
                mod._resolve_task_ownership = orig_own
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
