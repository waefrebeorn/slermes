"""twin for gateway/run.py:_platform_has_bot_credential."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/run.py"
    PY_FN = "_platform_has_bot_credential"
    C_FN = "gw_bot_credential_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        from gateway.config import Platform as _Platform
        plat = _Platform[(fx.get("platform") or "TELEGRAM").upper()]
        home = Path(tempfile.mkdtemp(prefix="wc_wa_"))
        sess = home / "session"
        if fx.get("creds"):
            sess.mkdir(parents=True)
            (sess / "creds.json").write_text("{}", encoding="utf-8")
        pcfg = types.SimpleNamespace(token=fx.get("token"), api_key=fx.get("api_key"), extra={"session_path": str(sess)})
        return "1" if self._fn(plat, pcfg) else "0"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
