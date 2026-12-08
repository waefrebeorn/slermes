"""twin for agent/monitoring/gateway_health_export.py:_enabled."""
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
    PY_FN = "_enabled"
    C_FN = "_enabled"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            import agent.monitoring.otlp_exporter as _oe
            mod = self._mod
            orig_cfg = mod._gateway_health_config
            orig_is = _oe.is_enabled
            try:
                mod._gateway_health_config = lambda cfg: {"enabled": True}
                _oe.is_enabled = lambda cfg: True
                a = mod._enabled({})
                _oe.is_enabled = lambda cfg: False
                b = mod._enabled({})
                mod._gateway_health_config = lambda cfg: {}
                _oe.is_enabled = lambda cfg: True
                c = mod._enabled({})
                return "%s:%s:%s" % (a, b, c)
            finally:
                mod._gateway_health_config = orig_cfg
                _oe.is_enabled = orig_is
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
