"""twin for agent/plugin_llm.py:_resolve_attribution."""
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
import types
from datetime import datetime, timedelta, timezone, UTC
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/plugin_llm.py"
    PY_FN = "_resolve_attribution"
    C_FN = "_resolve_attribution"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            orig = mod._main_config_value
            try:
                mod._main_config_value = lambda reader, default: "mainprov" if reader == "_read_main_provider" else "mainmodel"
                r1 = mod._resolve_attribution(provider_override="ov-p", model_override="ov-m", response=types.SimpleNamespace(model="gpt-x"), route_info={"provider": "route-p", "model": "route-m"})
                r2 = mod._resolve_attribution(provider_override="ov-p", model_override="ov-m", response=types.SimpleNamespace(model=None), route_info=None)
                r3 = mod._resolve_attribution(provider_override=None, model_override=None, response=types.SimpleNamespace(model="  "), route_info={})
                return "%s:%s|%s:%s|%s:%s" % (r1[0], r1[1], r2[0], r2[1], r3[0], r3[1])
            finally:
                mod._main_config_value = orig
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
