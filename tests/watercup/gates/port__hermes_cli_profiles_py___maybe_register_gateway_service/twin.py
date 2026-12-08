"""twin for hermes_cli/profiles.py:_maybe_register_gateway_service."""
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
    PY_FN = "_maybe_register_gateway_service"
    C_FN = "profile_maybe_register_gateway_service"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            orig = mod._s6_runtime_manager
            try:
                mod._s6_runtime_manager = lambda: None
                a = mod._maybe_register_gateway_service("prof1")
                seen = []
                class _Mgr:
                    def register_profile_gateway(self, name, start_now=False):
                        seen.append(name)
                mod._s6_runtime_manager = lambda: _Mgr()
                mod._maybe_register_gateway_service("prof1")
                class _Mgr2:
                    def register_profile_gateway(self, name, start_now=False):
                        raise ValueError("dup")
                mod._s6_runtime_manager = lambda: _Mgr2()
                b = mod._maybe_register_gateway_service("prof1")
                return "%s:%s:%s" % (a is None, seen, b is None)
            finally:
                mod._s6_runtime_manager = orig
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
