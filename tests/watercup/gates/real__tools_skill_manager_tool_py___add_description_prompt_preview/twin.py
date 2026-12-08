"""twin for tools/skill_manager_tool.py:_add_description_prompt_preview."""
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
    PY_FN = "_add_description_prompt_preview"
    C_FN = "_add_description_prompt_preview"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            f = mod._add_description_prompt_preview
            long = "---\nname: x\ndescription: " + "x" * 300 + "\n---\nbody\n"
            short = "---\nname: x\ndescription: tiny.\n---\nbody\n"
            r1 = {}
            out1 = f(r1, long)
            r2 = {}
            out2 = f(r2, short)
            return "%s:%s:%s" % ("system_prompt_preview" in out1, "system_prompt_preview" not in out2, out1 is r1)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
