"""twin for hermes_cli/profiles.py:_served_by_running_multiplexer."""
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
    PY_MODULE = "hermes_cli/profiles.py"
    PY_FN = "_served_by_running_multiplexer"
    C_FN = "_served_by_running_multiplexer"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            saved = sys.modules.get("hermes_cli.gateway")
            fake = types.ModuleType("hermes_cli.gateway")
            fake.named_profile_served_by_running_multiplexer = lambda name: name == "mine"
            try:
                sys.modules["hermes_cli.gateway"] = fake
                return "%s:%s" % (mod._served_by_running_multiplexer("mine"), mod._served_by_running_multiplexer("other"))
            finally:
                if saved is None:
                    sys.modules.pop("hermes_cli.gateway", None)
                else:
                    sys.modules["hermes_cli.gateway"] = saved
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
