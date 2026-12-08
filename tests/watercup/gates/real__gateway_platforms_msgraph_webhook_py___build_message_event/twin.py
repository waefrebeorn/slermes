"""twin for gateway/platforms/msgraph_webhook.py:_build_message_event."""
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
    PY_FN = "_build_message_event"
    C_FN = "_build_message_event"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = vars(self._mod).get("MSGraphWebhookAdapter")
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        obj.config = types.SimpleNamespace(extra={})
        obj.platform = types.SimpleNamespace(value="msgraph_webhook")
        r = obj._build_message_event(fx.get("notification") or {}, None)
        return "%s:%s" % (str(r.message_id)[:20], r.text.splitlines()[0] if r.text else "")


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
