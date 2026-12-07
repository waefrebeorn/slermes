"""twin for gateway/status.py:_build_runtime_status_record."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/status.py"
    PY_FN = "_build_runtime_status_record"
    C_FN = "_build_runtime_status_record"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_pid = mod._build_pid_record
        saved_utc = mod._utc_now_iso
        saved_code = mod._get_code_identity_fields
        try:
            mod._build_pid_record = lambda: {"pid": fx.get("pid"), "kind": "hermes-gateway"}
            mod._utc_now_iso = lambda: fx.get("iso")
            mod._get_code_identity_fields = lambda: {"code_sha": fx.get("code_sha"), "code_version": fx.get("code_version")}
            r = self._fn()
            return "%s|%s|%s|%s|%s|%s|%s|%s" % (r.get("pid"), r.get("gateway_state"), r.get("restart_requested"), r.get("active_agents"), (r.get("session_store") or {}).get("status"), r.get("updated_at"), r.get("code_sha"), r.get("code_version"))
        finally:
            mod._build_pid_record = saved_pid
            mod._utc_now_iso = saved_utc
            mod._get_code_identity_fields = saved_code

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
