"""twin for tools/skill_manager_tool.py:_attach_lint_findings."""
import io
import json
import logging
import os
import queue
import re
import sqlite3
import sys
import tempfile
import threading
import time
import types
from datetime import datetime, timedelta, timezone, UTC
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "tools/skill_manager_tool.py"
    PY_FN = "_attach_lint_findings"
    C_FN = "_attach_lint_findings"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-lint-"))
            smd = d / "s1" / "SKILL.md"
            smd.parent.mkdir(parents=True)
            smd.write_text("body\n", encoding="utf-8")
            saved = sys.modules.get("tools.skill_linter")
            fake = types.ModuleType("tools.skill_linter")
            fake.lint_skill = lambda p: [types.SimpleNamespace(severity="warn", rule="r1", message="found one")]
            fake.lint_content = lambda content, skill_dir=None: [types.SimpleNamespace(severity="warn", rule="r1", message="standing")]
            try:
                sys.modules["tools.skill_linter"] = fake
                r1 = {}
                mod._attach_lint_findings(r1, smd)
                r2 = {}
                mod._attach_lint_findings(r2, smd, before="old content")
                return "%s:%s:%s" % (r1.get("lint_warnings", [{}])[0].get("rule"), "advisory" in r1.get("lint_hint", ""), "lint_warnings" not in r2)
            finally:
                if saved is None:
                    sys.modules.pop("tools.skill_linter", None)
                else:
                    sys.modules["tools.skill_linter"] = saved
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
