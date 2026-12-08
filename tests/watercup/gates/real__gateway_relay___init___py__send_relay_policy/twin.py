"""twin for gateway/relay/__init__.py:send_relay_policy."""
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
    PY_FN = "send_relay_policy"
    C_FN = "send_relay_policy"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            saved = sys.modules.get("gateway.relay.auth")
            fake_auth = types.ModuleType("gateway.relay.auth")
            fake_auth.make_upgrade_token = lambda gid, sec: "tok123"
            origs = {k: getattr(mod, k) for k in ("relay_url", "relay_connection_auth", "_connector_url", "relay_platform_identities", "relay_relevance_policy", "_post_policy")}
            seen = []
            try:
                sys.modules["gateway.relay.auth"] = fake_auth
                mod.relay_url = lambda: "wss://relay.example/relay"
                mod.relay_connection_auth = lambda: ("gw-1", "secret")
                mod._connector_url = lambda u, p: "http://x" + p
                mod.relay_platform_identities = lambda: [("discord", "b1"), ("telegram", "")]
                mod.relay_relevance_policy = lambda platform=None: {"platform": platform} if platform == "discord" else None
                mod._post_policy = lambda **kw: (seen.append(kw["policy"]["platform"]), 200)[1]
                a = mod.send_relay_policy()
                mod._post_policy = lambda **kw: 500
                b = mod.send_relay_policy()
                return "%s:%s:%s" % (a, seen, b)
            finally:
                for _k, _v in origs.items():
                    setattr(mod, _k, _v)
                if saved is None:
                    sys.modules.pop("gateway.relay.auth", None)
                else:
                    sys.modules["gateway.relay.auth"] = saved
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
