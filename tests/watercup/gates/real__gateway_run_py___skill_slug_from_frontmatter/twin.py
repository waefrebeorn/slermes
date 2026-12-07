"""twin for gateway/run.py:_skill_slug_from_frontmatter."""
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
    PY_FN = "_skill_slug_from_frontmatter"
    C_FN = "gw_skill_slug_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        tmp = Path(tempfile.mkdtemp(prefix="wc_skill_")) / "SKILL.md"
        tmp.write_text(fx.get("content") or "", encoding="utf-8")
        r = self._fn(tmp)
        return "%s|%s" % (r[0] or "", r[1] or "")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
