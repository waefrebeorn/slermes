"""twin for gateway/relay/__init__.py:_post_provision."""
import io
import json
import logging
import os
import queue
import re
import sqlite3
import sys
import tempfile
import threading
import time
import types
from datetime import datetime, timedelta, timezone, UTC
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/relay/__init__.py"
    PY_FN = "_post_provision"
    C_FN = "_post_provision"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            orig = mod._json_post
            seen = {}
            state = {"payload": {"secret": "s3cr3t", "gatewayId": "gw-1"}}
            class _Resp:
                def read(self):
                    return json.dumps(state["payload"]).encode("utf-8")
            class _CM:
                def __enter__(self):
                    return _Resp()
                def __exit__(self, *a):
                    return False
            def _fake(url, token, body, timeout):
                seen["url"] = url
                seen["token"] = token
                seen["body"] = dict(body)
                return _CM()
            try:
                mod._json_post = _fake
                out = mod._post_provision(provision_url="http://x/relay/provision", access_token="tok", gateway_id="gw-1", platform="discord", bot_id="b1", gateway_endpoint=None, route_keys=[])
                first = (out.get("secret"), "instanceId" not in seen.get("body", {}))
                state["payload"] = {"secretIssued": False}
                out2 = mod._post_provision(provision_url="http://x/relay/provision", access_token="tok", gateway_id="gw-1", platform="discord", bot_id="b1", gateway_endpoint=None, route_keys=[])
                return "%s:%s:%s:%s" % (first[0], first[1], seen.get("token"), out2.get("secret") is None)
            finally:
                mod._json_post = orig
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
