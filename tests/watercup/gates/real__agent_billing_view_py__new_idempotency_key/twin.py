"""twin for agent/billing_view.py:new_idempotency_key."""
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
    PY_MODULE = "agent/billing_view.py"
    PY_FN = "new_idempotency_key"
    C_FN = "new_idempotency_key"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            import uuid as _uuid
            k = self._mod.new_idempotency_key()
            return "%d:%s" % (len(k), str(_uuid.UUID(k)) == k)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
