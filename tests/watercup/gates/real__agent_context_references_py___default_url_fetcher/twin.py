"""twin for agent/context_references.py:_default_url_fetcher."""
import asyncio
import json
import os
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/context_references.py"
    PY_FN = "_default_url_fetcher"
    C_FN = "_default_url_fetcher"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        saved = None
        wt_mod = None
        try:
            import tools.web_tools as _wt
            wt_mod = _wt
            saved = getattr(_wt, "web_extract_tool", None)
            if saved is not None:
                async def _fake_extract(urls, format="markdown"):
                    return "{\"results\": []}"
                _wt.web_extract_tool = _fake_extract
        except Exception:
            pass
        try:
            r = asyncio.run(self._fn(fx.get("url") or "https://x"))
            return "empty" if r == "" else str(r)[:40]
        except Exception as exc:
            return "exc:%s" % type(exc).__name__
        finally:
            if wt_mod is not None and saved is not None:
                wt_mod.web_extract_tool = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
