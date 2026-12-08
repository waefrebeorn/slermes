"""twin for gateway/platforms/msgraph_webhook.py:get_chat_info."""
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
    PY_FN = "get_chat_info"
    C_FN = "get_chat_info"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = vars(self._mod).get("MSGraphWebhookAdapter")
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        return str(asyncio.run(obj.get_chat_info(fx.get("chat_id") or "c1")))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
