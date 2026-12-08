"""twin for gateway/platforms/msgraph_webhook.py:_handle_validation."""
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
    PY_FN = "_handle_validation"
    C_FN = "_handle_validation"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        self._mod.web = types.SimpleNamespace(Response=lambda status=200, text="", content_type=None: types.SimpleNamespace(status=status, text=text))
        owner_cls = vars(self._mod).get("MSGraphWebhookAdapter")
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        obj._source_ip_allowed = lambda req: True
        req = types.SimpleNamespace(query={"validationToken": fx.get("token") or "abc123"})
        r = asyncio.run(obj._handle_validation(req))
        return "%s:%s" % (r.status, r.text)


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
