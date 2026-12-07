"""twin for hermes_cli/main.py:_resolve_last_session."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/main.py"
    PY_FN = "_resolve_last_session"
    C_FN = "_resolve_last_session"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import contextlib as _cl
        src_stub = types.ModuleType("agent.session_source")
        src_stub.CLI_FAMILY_SOURCES = {"cli", "tui"}
        saved_src = sys.modules.get("agent.session_source")
        saved_db = mod._session_db
        saved_ws = mod._resolve_workspace_key
        class _FakeDB:
            def search_sessions(self, source=None, limit=1, workspace_key=None, skip_launch_stubs=False):
                if workspace_key:
                    return [{"id": fx.get("ws_sessions")}] if fx.get("ws_sessions") else []
                return [{"id": fx.get("global_session")}] if fx.get("global_session") else []
        try:
            sys.modules["agent.session_source"] = src_stub
            mod._session_db = lambda: _cl.nullcontext(_FakeDB())
            mod._resolve_workspace_key = lambda: fx.get("ws_key")
            r = self._fn(fx.get("source") or "cli")
            return r if r else "none"
        finally:
            if saved_src is None:
                sys.modules.pop("agent.session_source", None)
            else:
                sys.modules["agent.session_source"] = saved_src
            mod._session_db = saved_db
            mod._resolve_workspace_key = saved_ws

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
