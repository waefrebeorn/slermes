"""twin for agent/monitoring/gateway_health_export.py:_supervision_mode."""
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
    PY_MODULE = "agent/monitoring/gateway_health_export.py"
    PY_FN = "_supervision_mode"
    C_FN = "_supervision_mode"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            keys = ["INVOCATION_ID", "S6_CMD_ARG0", "S6_VERSION", "container", "LAUNCHD_SOCKET"]
            saved = {k: os.environ.get(k) for k in keys}
            try:
                for _k in keys:
                    os.environ.pop(_k, None)
                a = mod._supervision_mode()
                os.environ["INVOCATION_ID"] = "inv-1"
                b = mod._supervision_mode()
                os.environ.pop("INVOCATION_ID", None)
                os.environ["S6_VERSION"] = "3"
                c = mod._supervision_mode()
                os.environ.pop("S6_VERSION", None)
                os.environ["container"] = "docker"
                d = mod._supervision_mode()
                return "%s|%s|%s|%s" % (a, b, c, d)
            finally:
                for _k, _v in saved.items():
                    if _v is None:
                        os.environ.pop(_k, None)
                    else:
                        os.environ[_k] = _v
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
