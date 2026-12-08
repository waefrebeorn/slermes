"""twin for gateway/platforms/msgraph_webhook.py:_remember_receipt."""
import asyncio
import collections
import ipaddress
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
    PY_FN = "_remember_receipt"
    C_FN = "_remember_receipt"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = vars(self._mod).get("MSGraphWebhookAdapter")
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        obj._seen_receipts = set()
        obj._seen_receipt_order = collections.deque()
        obj._max_seen_receipts = 2
        obj._remember_receipt("a")
        obj._remember_receipt("b")
        obj._remember_receipt("c")
        return "%d:%s" % (len(obj._seen_receipts), list(obj._seen_receipt_order))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
