"""twin for gateway/platforms/base.py:_format_exec_approval."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/platforms/base.py"
    PY_FN = "_format_exec_approval"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.BasePlatformAdapter):
            async def connect(self):
                return True
            async def disconnect(self):
                return None
            async def get_chat_info(self, chat_id):
                return {}
            async def send(self, chat_id, content, **kw):
                return None
        R = object.__new__(_Sub)
        seen = {}
        def _render(adapter, command, reason, smart, full):
            seen.update(command=command, reason=reason, smart=smart, full=full)
            return (fx.get("rendered") or "",)
        saved = (mod.render_exec_approval, mod.ea_default_reason_text)
        try:
            mod.render_exec_approval = _render
            mod.ea_default_reason_text = lambda: "DEFAULT_REASON"
            r = R._format_exec_approval(fx.get("command"), fx.get("description"), bool(fx.get("smart_denied")), bool(fx.get("full_shown")))
            return "%s|%s|%d|%d|%s" % (seen.get("command") or "", seen.get("reason") or "", 1 if seen.get("smart") else 0, 1 if seen.get("full") else 0, r)
        finally:
            (mod.render_exec_approval, mod.ea_default_reason_text) = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
