"""twin for gateway/platforms/msgraph_webhook.py:disconnect."""
import asyncio
import collections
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
    PY_MODULE = "gateway/platforms/msgraph_webhook.py"
    PY_FN = "disconnect"
    C_FN = "disconnect"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = vars(self._mod).get("MSGraphWebhookAdapter")
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        obj._runner = None
        obj._mark_disconnected = lambda: None
        return str(asyncio.run(obj.disconnect()))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
