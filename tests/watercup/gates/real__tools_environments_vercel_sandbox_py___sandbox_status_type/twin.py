"""twin for tools/environments/vercel_sandbox.py:_sandbox_status_type."""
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
import types
from datetime import datetime, timedelta, timezone, UTC
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "tools/environments/vercel_sandbox.py"
    PY_FN = "_sandbox_status_type"
    C_FN = "_sandbox_status_type"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            mod._sandbox_status_type.cache_clear()
            mod._ensure_vercel_sdk = lambda: None
            class _FakeStatus:
                RUNNING = "running"
                ABORTED = "aborted"
                FAILED = "failed"
                STOPPED = "stopped"
            class _FakeResources:
                def __init__(self, vcpus=None, memory=None):
                    self.vcpus = vcpus
                    self.memory = memory
            class _FakeSandboxInst:
                def __init__(self):
                    self.status = "running"
                    self.sandbox = types.SimpleNamespace(cwd="/vercel/sandbox")
                def run_command(self, *a, **k):
                    return types.SimpleNamespace(output=lambda: "/home/sandbox", exit_code=0)
            class _FakeSandbox:
                seen = []
                @classmethod
                def create(cls, **kw):
                    cls.seen.append(kw)
                    return _FakeSandboxInst()
            fake_mod = types.ModuleType("vercel.sandbox")
            fake_mod.Sandbox = _FakeSandbox
            fake_mod.Resources = _FakeResources
            fake_mod.SandboxStatus = _FakeStatus
            saved_mods = {k: sys.modules.get(k) for k in ("vercel", "vercel.sandbox")}
            _pkg = types.ModuleType("vercel")
            _pkg.sandbox = fake_mod
            sys.modules["vercel"] = _pkg
            sys.modules["vercel.sandbox"] = fake_mod
            try:
                cls = mod._sandbox_status_type()
                return "%s:%s" % (cls.__name__, hasattr(cls, "RUNNING"))
            finally:
                for _k, _v in saved_mods.items():
                    if _v is None:
                        sys.modules.pop(_k, None)
                    else:
                        sys.modules[_k] = _v
                mod._sandbox_status_type.cache_clear()
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
