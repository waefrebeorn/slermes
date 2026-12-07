"""twin for hermes_cli/plugins.py:inject_gateway_message."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/plugins.py"
    PY_FN = "inject_gateway_message"
    C_FN = "inject_gateway_message"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "inject_gateway_message" in vars(_v):
                owner_cls = _v
                break
        obj = object.__new__(owner_cls)
        obj._gateway_message_injector = (object(), lambda **kw: bool(fx.get("delivered"))) if fx.get("present") else None
        return str(obj.inject_gateway_message(text="hi"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
