"""twin for gateway/relay/__init__.py:self_provision_relay."""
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
    PY_MODULE = "gateway/relay/__init__.py"
    PY_FN = "self_provision_relay"
    C_FN = "self_provision_relay"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            orig = mod._self_provision
            try:
                mod._self_provision = lambda: vars(mod)["_PROVISIONED"]
                a = mod.self_provision_relay()
                mod._self_provision = lambda: vars(mod)["_SKIPPED"]
                b = mod.self_provision_relay()
                return "%s:%s" % (a, b)
            finally:
                mod._self_provision = orig
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
