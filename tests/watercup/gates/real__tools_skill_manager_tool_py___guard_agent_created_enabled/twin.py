"""twin for tools/skill_manager_tool.py:_guard_agent_created_enabled."""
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
    PY_MODULE = "tools/skill_manager_tool.py"
    PY_FN = "_guard_agent_created_enabled"
    C_FN = "_guard_agent_created_enabled"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            import importlib as _il
            mod = self._mod
            cfgmod = _il.import_module("hermes_cli.config")
            orig = cfgmod.load_config
            try:
                cfgmod.load_config = lambda: {"skills": {"guard_agent_created": True}}
                a = mod._guard_agent_created_enabled()
                cfgmod.load_config = lambda: {}
                b = mod._guard_agent_created_enabled()
                def _boom():
                    raise RuntimeError("cfg down")
                cfgmod.load_config = _boom
                c = mod._guard_agent_created_enabled()
                return "%s:%s:%s" % (a, b, c)
            finally:
                cfgmod.load_config = orig
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
