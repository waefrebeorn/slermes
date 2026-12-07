"""twin for gateway/platforms/base.py:prepare_tts_text."""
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
    PY_FN = "prepare_tts_text"
    C_FN = "gw_prepare_tts_fallback_core"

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
        import speech.synthesis.text_normalize as _tn
        saved = _tn.prepare_spoken_text
        try:
            if fx.get("delegate_raises"):
                def _boom(text, max_chars=None):
                    raise RuntimeError("boom")
                _tn.prepare_spoken_text = _boom
            else:
                _tn.prepare_spoken_text = lambda text, max_chars=None: "DELEGATE:" + text
            r = R.prepare_tts_text(fx.get("text") or "")
            return r if fx.get("delegate_raises") else "DELEGATE:" + (fx.get("text") or "")
        finally:
            _tn.prepare_spoken_text = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
