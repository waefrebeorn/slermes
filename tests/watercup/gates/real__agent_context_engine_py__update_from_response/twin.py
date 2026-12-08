"""twin for agent/context_engine.py:update_from_response."""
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
    PY_MODULE = "agent/context_engine.py"
    PY_FN = "update_from_response"
    C_FN = "update_from_response"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = vars(self._mod).get("ContextEngine")
        if owner_cls is None:
            return "noclass"
        class _Impl(owner_cls):
            @property
            def name(self):
                return "impl"
            def update_from_response(self, usage):
                return None
            def should_compress(self, prompt_tokens=None):
                return False
            def compress(self, messages, **kw):
                return messages
        obj = object.__new__(_Impl)
        try:
            r = owner_cls.update_from_response(obj, {"prompt_tokens": 1})
            return str(r)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
