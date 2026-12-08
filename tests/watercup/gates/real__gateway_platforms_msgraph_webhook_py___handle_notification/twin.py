"""twin for gateway/platforms/msgraph_webhook.py:_handle_notification."""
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
    PY_FN = "_handle_notification"
    C_FN = "_handle_notification"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        self._mod.web = types.SimpleNamespace(Response=lambda status=200, text="", content_type=None: types.SimpleNamespace(status=status, text=text), json_response=lambda data=None, status=200: types.SimpleNamespace(status=status, _data=data))
        owner_cls = vars(self._mod).get("MSGraphWebhookAdapter")
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        obj._source_ip_allowed = lambda req: True
        obj._accepted_resources = []
        obj._client_state = "s3cr3t"
        obj._notification_scheduler = lambda n, e: None
        obj.config = types.SimpleNamespace(extra={})
        obj.platform = types.SimpleNamespace(value="msgraph_webhook")
        obj._seen_receipts = set()
        obj._seen_receipt_order = collections.deque()
        obj._max_seen_receipts = 100
        obj._max_body_bytes = 1048576
        obj._accepted_count = 0
        obj._duplicate_count = 0
        body = json.dumps({"value": [{"resource": "me/messages", "changeType": "created", "clientState": "s3cr3t", "subscriptionId": "sub1"}]}).encode()
        class _Req:
            query = {}
            content_length = len(body)
            async def read(self):
                return body
        r = asyncio.run(obj._handle_notification(_Req()))
        return str(r.status)


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
