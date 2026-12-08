"""twin for gateway/relay/__init__.py:_post_policy."""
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
    PY_FN = "_post_policy"
    C_FN = "_post_policy"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            import urllib.error as _ue
            mod = self._mod
            orig = mod._json_post
            class _Resp:
                status = 200
            class _CM:
                def __enter__(self):
                    return _Resp()
                def __exit__(self, *a):
                    return False
            def _ok(url, token, body, timeout):
                return _CM()
            def _http403(url, token, body, timeout):
                raise _ue.HTTPError(url, 403, "Forbidden", hdrs=None, fp=None)
            try:
                mod._json_post = _ok
                a = mod._post_policy(policy_url="http://x/relay/policy", token="t", policy={})
                mod._json_post = _http403
                b = mod._post_policy(policy_url="http://x/relay/policy", token="t", policy={})
                return "%d:%d" % (a, b)
            finally:
                mod._json_post = orig
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
