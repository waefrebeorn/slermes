"""twin for agent/lsp/eventlog.py:log_spawn_failed."""
import json
import logging
import os
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/lsp/eventlog.py"
    PY_FN = "log_spawn_failed"
    C_FN = "log_spawn_failed"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        records = []
        class _H(logging.Handler):
            def emit(self, record):
                records.append(record)
        lg = logging.getLogger("hermes.lint.lsp")
        lg.setLevel(logging.DEBUG)
        lg.addHandler(_H())
        lg.propagate = False
        self._fn(fx.get("server_id") or "pyright", fx.get("root") or "C:/ws", RuntimeError("nope"))
        return "%s:%s" % (records[0].levelname, records[0].getMessage()) if records else "none"


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
