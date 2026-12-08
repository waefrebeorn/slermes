"""twin for agent/monitoring/gateway_health_export.py:_install_id."""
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
    PY_FN = "_install_id"
    C_FN = "_install_id"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            saved = sys.modules.get("agent.monitoring.policy")
            fake = types.ModuleType("agent.monitoring.policy")
            fake.ensure_install_id = lambda cfg: "inst-from-policy"
            try:
                sys.modules["agent.monitoring.policy"] = fake
                return mod._install_id({})
            finally:
                if saved is None:
                    sys.modules.pop("agent.monitoring.policy", None)
                else:
                    sys.modules["agent.monitoring.policy"] = saved
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
