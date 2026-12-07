"""twin for gateway/relay/ws_transport.py:auth_revoked."""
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
    PY_FN = "auth_revoked"
    C_FN = "auth_revoked"

    def call(self, inp, inputs, idx=0):
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "auth_revoked" in vars(_v):
                owner_cls = _v
                break
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        obj._auth_revoked = False
        return str(obj.auth_revoked)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
