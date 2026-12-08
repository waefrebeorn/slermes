"""twin for hermes_cli/profiles.py:read_profile_meta."""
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
    PY_MODULE = "hermes_cli/profiles.py"
    PY_FN = "read_profile_meta"
    C_FN = "profile_read_profile_meta"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-meta-"))
            pd = d / "prof"
            pd.mkdir(parents=True)
            (pd / "profile.yaml").write_text("description: '  My desc '\ndisplay_name: Pretty\ndescription_auto: true\nprevious_names: ['a', 'a', ' b ']\nui_meta:\n  hermes-bots:\n    title: Botty\n", encoding="utf-8")
            a = mod.read_profile_meta(pd)
            b = mod.read_profile_meta(d / "nope")
            return "%s:%s:%s:%s:%s:%s" % (a["description"], a["display_name"], a["bot_title"], ",".join(a["previous_names"]), b["description"] == "", b["display_name"] == "")
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
