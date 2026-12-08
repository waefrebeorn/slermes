"""twin for tools/skill_manager_tool.py:apply_skill_pending."""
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
    PY_MODULE = "tools/skill_manager_tool.py"
    PY_FN = "apply_skill_pending"
    C_FN = "apply_skill_pending"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            orig_from = mod._skill_manage_from
            try:
                mod._skill_manage_from = lambda payload, **extra: "replayed:" + str(payload.get("action", ""))
                r = mod.apply_skill_pending({"action": "create", "name": "s1"})
                return "%s:%s" % (r, mod._skill_gate_bypass.get())
            finally:
                mod._skill_manage_from = orig_from
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
