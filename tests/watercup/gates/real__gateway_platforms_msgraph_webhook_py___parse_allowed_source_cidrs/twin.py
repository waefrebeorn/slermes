"""twin for gateway/platforms/msgraph_webhook.py:_parse_allowed_source_cidrs."""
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
    PY_FN = "_parse_allowed_source_cidrs"
    C_FN = "_parse_allowed_source_cidrs"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn(fx.get("raw") or "10.0.0.0/8, bad")
        return str([str(n) for n in r])


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
