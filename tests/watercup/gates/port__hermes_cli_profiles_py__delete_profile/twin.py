"""twin for hermes_cli/profiles.py:delete_profile."""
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
    PY_MODULE = "hermes_cli/profiles.py"
    PY_FN = "delete_profile"
    C_FN = "profile_delete_profile"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            import shutil
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-delp-"))
            home = d / "home"
            pd = home / "profiles" / "agentx"
            pd.mkdir(parents=True)
            (pd / "marker.txt").write_text("x", encoding="utf-8")
            patches = {"_check_gateway_running": lambda p: False, "_find_our_wrapper": lambda canon: None, "_print_delete_summary": lambda *a, **k: None, "_cleanup_gateway_service": lambda *a, **k: None, "_maybe_unregister_gateway_service": lambda *a, **k: None, "_stop_profile_backends": lambda *a, **k: None, "_stop_bot_desktop": lambda *a, **k: None, "mark_named_profile_deleted": lambda *a, **k: None, "_retarget_active_profile": lambda *a, **k: None, "_notify_multiplexer": lambda *a, **k: None, "_purge_identity": lambda canon: True, "wait_profile_unowned": lambda p: True, "record_delete_finished": lambda p: None, "_existing_profile_dir": lambda name: (mod.normalize_profile_name(name), pd), "_rmtree_with_retry": lambda p, f: shutil.rmtree(p)}
            _SENT = object()
            origs = {k: mod.__dict__.get(k, _SENT) for k in patches}
            saved_mcp = sys.modules.get("tools.mcp.lifecycle")
            fake_mcp = types.ModuleType("tools.mcp.lifecycle")
            fake_mcp.shutdown_mcp_servers = lambda **k: None
            try:
                for _k, _v in patches.items():
                    mod.__dict__[_k] = _v
                sys.modules["tools.mcp.lifecycle"] = fake_mcp
                result = mod.delete_profile("agentx", yes=True)
                return "%s:%s" % (result == pd, pd.exists())
            finally:
                for _k, _v in origs.items():
                    if _v is _SENT:
                        mod.__dict__.pop(_k, None)
                    else:
                        mod.__dict__[_k] = _v
                if saved_mcp is None:
                    sys.modules.pop("tools.mcp.lifecycle", None)
                else:
                    sys.modules["tools.mcp.lifecycle"] = saved_mcp
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
