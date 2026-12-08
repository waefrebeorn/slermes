"""twin for tools/skill_manager_tool.py:_apply_skill_write_gate."""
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
    PY_FN = "_apply_skill_write_gate"
    C_FN = "_apply_skill_write_gate"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            saved = sys.modules.get("tools.write_approval")
            fake = types.ModuleType("tools.write_approval")
            fake.SKILLS = "skills"
            state = {"decision": types.SimpleNamespace(allow=True, blocked=False, message="")}
            fake.evaluate_gate = lambda kind: state["decision"]
            fake.skill_gist = lambda action, name, **kw: "gist"
            fake.stage_write = lambda kind, payload, summary=None, origin=None: {"id": "p1"}
            fake.current_origin = lambda: "foreground"
            try:
                sys.modules["tools.write_approval"] = fake
                a = mod._apply_skill_write_gate("create", "s1", content="x")
                state["decision"] = types.SimpleNamespace(allow=False, blocked=True, message="nope-blocked")
                b = mod._apply_skill_write_gate("create", "s1", content="x")
                state["decision"] = types.SimpleNamespace(allow=False, blocked=False, message="staged-msg")
                c = mod._apply_skill_write_gate("create", "s1", content="x")
                tok = mod._skill_gate_bypass.set(True)
                try:
                    dd = mod._apply_skill_write_gate("create", "s1", content="x")
                finally:
                    mod._skill_gate_bypass.reset(tok)
                return "%s:%s:%s:%s:%s" % (a is None, "nope-blocked" in str(b), '"pending_id": "p1"' in str(c), '"staged": true' in str(c), dd is None)
            finally:
                if saved is None:
                    sys.modules.pop("tools.write_approval", None)
                else:
                    sys.modules["tools.write_approval"] = saved
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
