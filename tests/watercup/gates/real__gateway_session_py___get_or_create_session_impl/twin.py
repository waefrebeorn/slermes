"""twin for gateway/session.py:_get_or_create_session_impl."""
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
    PY_MODULE = "gateway/session.py"
    PY_FN = "_get_or_create_session_impl"
    C_FN = "_get_or_create_session_impl"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        from gateway.config import Platform
        src_cls = vars(self._mod).get("SessionSource")
        if src_cls is None:
            return "noclass"
        source = src_cls(platform=Platform.LOCAL, chat_id="1")
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_get_or_create_session_impl" in vars(_v):
                owner_cls = _v
                break
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        obj._lock = threading.RLock()
        obj._entries = {}
        obj._entry_locked = lambda key: None
        obj._generate_session_key = lambda source: "k"
        obj._ensure_loaded_locked = lambda: None
        try:
            r = obj._get_or_create_session_impl(source)
            return "value:%s" % type(r).__name__
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
