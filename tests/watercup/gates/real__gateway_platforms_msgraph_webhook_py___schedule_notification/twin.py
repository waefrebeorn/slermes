"""twin for gateway/platforms/msgraph_webhook.py:_schedule_notification."""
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
    PY_FN = "_schedule_notification"
    C_FN = "_schedule_notification"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = vars(self._mod).get("MSGraphWebhookAdapter")
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        calls = []
        obj._notification_scheduler = lambda n, e: calls.append(n.get("resource"))
        r = asyncio.run(obj._schedule_notification(fx.get("notification") or {"resource": "me/messages"}, types.SimpleNamespace()))
        return "%s:%s" % (r, calls)


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
