"""twin for agent/transports/codex.py:_profile_declared_efforts."""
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
    PY_MODULE = "agent/transports/codex.py"
    PY_FN = "_profile_declared_efforts"
    C_FN = "_profile_declared_efforts"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            saved = sys.modules.get("providers")
            fake = types.ModuleType("providers")
            def _profile(name):
                if name == "customx":
                    return types.SimpleNamespace(supported_reasoning_efforts=lambda model: ("low", "high"))
                return None
            fake.get_provider_profile = _profile
            try:
                sys.modules["providers"] = fake
                a = mod._profile_declared_efforts("customx", "gpt-5")
                b = mod._profile_declared_efforts("unknownprov", "gpt-5")
                return "%s|%s" % (",".join(a) if a else a, b)
            finally:
                if saved is None:
                    sys.modules.pop("providers", None)
                else:
                    sys.modules["providers"] = saved
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
