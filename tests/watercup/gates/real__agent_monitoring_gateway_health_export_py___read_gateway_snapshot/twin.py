"""twin for agent/monitoring/gateway_health_export.py:_read_gateway_snapshot."""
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
    PY_FN = "_read_gateway_snapshot"
    C_FN = "_read_gateway_snapshot"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            saved = sys.modules.get("gateway.status")
            fake = types.ModuleType("gateway.status")
            fake.read_runtime_status = lambda: {"pid": 1}
            seen = {}
            def _snap(runtime, **kw):
                seen["runtime"] = runtime
                seen.update(kw)
                return "snap-obj"
            orig_build = mod.build_gateway_health_snapshot
            orig_install = mod._install_id
            orig_profile = mod._profile
            orig_version = mod._version
            orig_sup = mod._supervision_mode
            try:
                sys.modules["gateway.status"] = fake
                mod.build_gateway_health_snapshot = _snap
                mod._install_id = lambda cfg: "inst-1"
                mod._profile = lambda: "workprof"
                mod._version = lambda: "9.9.9"
                mod._supervision_mode = lambda: "manual"
                out = mod._read_gateway_snapshot({})
                return "%s:%s:%s:%s" % (out, seen.get("gateway_running"), seen.get("install_id"), seen.get("profile"))
            finally:
                mod.build_gateway_health_snapshot = orig_build
                mod._install_id = orig_install
                mod._profile = orig_profile
                mod._version = orig_version
                mod._supervision_mode = orig_sup
                if saved is None:
                    sys.modules.pop("gateway.status", None)
                else:
                    sys.modules["gateway.status"] = saved
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
