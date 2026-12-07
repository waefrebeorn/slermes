"""twin for gateway/relay/adapter.py:_mint_prompt."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/relay/adapter.py"
    PY_FN = "_mint_prompt"
    C_FN = "_mint_prompt"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.RelayAdapter):
            pass
        import time as _time
        import secrets as _secrets
        R = object.__new__(_Sub)
        R._prompt_owner_nonce = fx.get("nonce")
        R._pending_prompts = {k: dict(v) for k, v in (fx.get("pending") or {}).items()}
        saved_time = _time.time
        saved_hex = _secrets.token_hex
        try:
            _time.time = lambda: float(fx.get("now") or 0)
            _secrets.token_hex = lambda n: fx.get("token_hex") or "deadbeef"
            pid = R._mint_prompt(fx.get("kind") or "approval", dict(fx.get("state") or {}), float(fx.get("timeout_s") or 3600.0))
            st = R._pending_prompts.get(pid) or {}
            return "%s|%s|%d" % (pid, st.get("expires_at"), len(R._pending_prompts))
        finally:
            _time.time = saved_time
            _secrets.token_hex = saved_hex

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
