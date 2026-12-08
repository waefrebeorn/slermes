"""twin for gateway/platforms/msgraph_webhook.py:_handle_health."""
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
    PY_FN = "_handle_health"
    C_FN = "_handle_health"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        self._mod.web = types.SimpleNamespace(Response=lambda status=200, text="", content_type=None: types.SimpleNamespace(status=status, text=text), json_response=lambda data=None, status=200: types.SimpleNamespace(status=status, _data=data))
        owner_cls = vars(self._mod).get("MSGraphWebhookAdapter")
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        obj._source_ip_allowed = lambda req: True
        obj._webhook_path = "/graph"
        obj._accepted_count = 1
        obj._duplicate_count = 0
        obj.platform = types.SimpleNamespace(value="msgraph_webhook")
        r = asyncio.run(obj._handle_health(types.SimpleNamespace()))
        return "%s:%s:%s" % (r.status, r._data.get("accepted"), r._data.get("platform"))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
