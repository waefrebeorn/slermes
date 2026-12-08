"""twin for tools/skill_manager_tool.py:_security_scan_skill."""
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
    PY_FN = "_security_scan_skill"
    C_FN = "_security_scan_skill"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            orig_req = mod._scan_required
            orig_scan = mod.scan_skill
            orig_allow = mod.should_allow_install
            orig_fmt = mod.format_scan_report
            try:
                mod._scan_required = lambda: False
                a = mod._security_scan_skill(Path("whatever"))
                mod._scan_required = lambda: True
                mod.scan_skill = lambda skill_dir, source=None, files=None: "sentinel-result"
                mod.should_allow_install = lambda result: (True, "ok")
                b = mod._security_scan_skill(Path("whatever"))
                mod.should_allow_install = lambda result: (False, "bad stuff")
                mod.format_scan_report = lambda result: "REPORT"
                c = mod._security_scan_skill(Path("whatever"))
                return "%s:%s:%s" % (a is None, b is None, "REPORT" in c)
            finally:
                mod._scan_required = orig_req
                mod.scan_skill = orig_scan
                mod.should_allow_install = orig_allow
                mod.format_scan_report = orig_fmt
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
