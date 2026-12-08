"""twin for gateway/relay/__init__.py:register_relay_adapter."""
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
    PY_FN = "register_relay_adapter"
    C_FN = "register_relay_adapter"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            saved = {k: sys.modules.get(k) for k in ("gateway.relay.ws_transport", "gateway.platform_registry", "gateway.relay.adapter", "gateway.relay.descriptor")}
            seen = {"forget": [], "entries": []}
            class _FakeTransport:
                def __init__(self, *a, **k):
                    self.args = a
                    self.kwargs = k
            class _FakeAdapter:
                def __init__(self, config, placeholder, transport=None):
                    self.config = config
                    self.placeholder = placeholder
                    self.transport = transport
            class _FakeDescriptor:
                def __init__(self, **kw):
                    self.kw = kw
            class _FakeEntry:
                def __init__(self, **kw):
                    self.kw = kw
            wt = types.ModuleType("gateway.relay.ws_transport")
            wt.forget_credentials_refusal = lambda url: seen["forget"].append(url)
            wt.WebSocketRelayTransport = _FakeTransport
            pr = types.ModuleType("gateway.platform_registry")
            pr.PlatformEntry = _FakeEntry
            pr.platform_registry = types.SimpleNamespace(register=lambda e: seen["entries"].append(e))
            ad = types.ModuleType("gateway.relay.adapter")
            ad.RelayAdapter = _FakeAdapter
            de = types.ModuleType("gateway.relay.descriptor")
            de.CONTRACT_VERSION = "v1"
            de.CapabilityDescriptor = _FakeDescriptor
            orig_dis = mod.relay_explicitly_disabled
            orig_url = mod.relay_url
            try:
                sys.modules["gateway.relay.ws_transport"] = wt
                sys.modules["gateway.platform_registry"] = pr
                sys.modules["gateway.relay.adapter"] = ad
                sys.modules["gateway.relay.descriptor"] = de
                mod.relay_explicitly_disabled = lambda: False
                mod.relay_url = lambda: "wss://relay.example/relay"
                r = mod.register_relay_adapter()
                entry = seen["entries"][0] if seen["entries"] else None
                adapter = entry.kw["adapter_factory"]({"x": 1}) if entry else None
                return "%s:%s:%s:%s:%s" % (r, entry.kw["name"] if entry else "-", type(adapter.transport).__name__ if adapter else "-", seen["forget"], adapter.transport.args[0] if adapter and adapter.transport else "-")
            finally:
                mod.relay_explicitly_disabled = orig_dis
                mod.relay_url = orig_url
                for _k, _v in saved.items():
                    if _v is None:
                        sys.modules.pop(_k, None)
                    else:
                        sys.modules[_k] = _v
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
