"""twin for gateway/relay/ws_transport.py:_close_code_of."""
import asyncio
import contextlib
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
    PY_MODULE = "gateway/relay/ws_transport.py"
    PY_FN = "_close_code_of"
    C_FN = "_close_code_of"

    def call(self, inp, inputs, idx=0):
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_close_code_of" in vars(_v):
                owner_cls = _v
                break
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        r = owner_cls._close_code_of(RuntimeError("boom"))
        return "None" if r is None else str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
