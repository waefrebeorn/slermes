"""twin for hermes_cli/auth.py:_migrate_stale_nous_portal_url."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/auth.py"
    PY_FN = "_migrate_stale_nous_portal_url"
    C_FN = "_migrate_stale_nous_portal_url"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import hermes_cli.auth_nous as _an
        providers = {"nous": {"portal_base_url": fx.get("stored") or "https://old.example/x"}}
        saved_hosts = getattr(_an, "_NOUS_STALE_PORTAL_HOSTS", None)
        saved_def = getattr(_an, "DEFAULT_NOUS_PORTAL_URL", None)
        try:
            if saved_hosts is not None:
                _an._NOUS_STALE_PORTAL_HOSTS = frozenset({"old.example"})
            if saved_def is not None:
                _an.DEFAULT_NOUS_PORTAL_URL = "https://new.example"
            _an._migrate_stale_nous_portal_url(providers)
            return str(providers["nous"]["portal_base_url"])
        finally:
            if saved_hosts is not None:
                _an._NOUS_STALE_PORTAL_HOSTS = saved_hosts
            if saved_def is not None:
                _an.DEFAULT_NOUS_PORTAL_URL = saved_def

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
