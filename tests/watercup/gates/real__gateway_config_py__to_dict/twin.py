"""twin for gateway/config.py:to_dict."""
import json
import os
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/config.py"
    PY_FN = "to_dict"
    C_FN = "to_dict"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "to_dict" in vars(_v):
                if getattr(_v, "__abstractmethods__", None):
                    continue
                owner_cls = _v
                break
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        obj.platforms = {}
        obj.reset_triggers = []
        obj.quick_commands = {}
        obj.sessions_dir = Path("/tmp/sessions")
        obj.streaming = types.SimpleNamespace(to_dict=lambda: {})
        obj.session_store_max_age_days = 0
        obj.profile_routes = []
        try:
            r = obj.to_dict()
            return "count:%d" % len(r) if isinstance(r, dict) else str(r)
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
