"""twin for gateway/slash_commands.py:_typed_command_prefix_for."""
import asyncio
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
    PY_MODULE = "gateway/slash_commands.py"
    PY_FN = "_typed_command_prefix_for"
    C_FN = "_typed_command_prefix_for"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        from gateway.config import Platform
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_typed_command_prefix_for" in vars(_v):
                owner_cls = _v
                break
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        obj.adapters = {}
        try:
            r = obj._typed_command_prefix_for(Platform.LOCAL)
            return str(r)
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
