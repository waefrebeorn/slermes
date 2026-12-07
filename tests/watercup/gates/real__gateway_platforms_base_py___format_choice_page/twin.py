"""twin for gateway/platforms/base.py:_format_choice_page."""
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
    PY_FN = "_format_choice_page"
    C_FN = "gw_choice_page_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        opts = list(range(int(fx.get("total") or 0)))
        page_opts, meta = mod.BasePlatformAdapter._format_choice_page(opts, int(fx.get("page") or 0), int(fx.get("per_page") or 10))
        return "%d|%d|%d|%d|%d|%s" % (meta["page"], meta["total_pages"], meta["start"], meta["end"], meta["total"], meta["page_info"])

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
