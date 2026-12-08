"""twin for agent/transports/codex_app_server_session.py:_approval_choice_to_codex_decision."""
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
    PY_MODULE = "agent/transports/codex_app_server_session.py"
    PY_FN = "_approval_choice_to_codex_decision"
    C_FN = "_approval_choice_to_codex_decision"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            f = self._mod._approval_choice_to_codex_decision
            return "%s|%s|%s|%s|%s|%s" % (f("once"), f("session"), f("always"), f("deny"), f("timeout"), f("bogus"))
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
