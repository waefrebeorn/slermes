"""twin for gateway/platforms/base.py:context_note."""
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
    PY_FN = "context_note"
    C_FN = "gw_context_note_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import tools.credential_files as _cf
        saved = _cf.to_agent_visible_cache_path
        try:
            _cf.to_agent_visible_cache_path = lambda p: fx.get("path_token")
            cm = mod.CachedMedia(path=fx.get("path") or "", media_type=fx.get("mime") or "", kind=fx.get("kind") or "", display_name=fx.get("display_name") or "")
            return cm.context_note()
        finally:
            _cf.to_agent_visible_cache_path = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
