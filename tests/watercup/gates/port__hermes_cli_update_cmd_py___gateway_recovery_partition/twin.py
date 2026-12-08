"""twin for hermes_cli/update_cmd_fleet.py:_gateway_recovery_partition."""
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
    PY_MODULE = "hermes_cli/update_cmd_fleet.py"
    PY_FN = "_gateway_recovery_partition"
    C_FN = "_gateway_recovery_partition"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            plan = types.SimpleNamespace(runtimes=[
                types.SimpleNamespace(kind="gateway", profile="prof-a", supervisor="systemd"),
                types.SimpleNamespace(kind="gateway", profile="prof-b", supervisor="manual"),
                types.SimpleNamespace(kind="serve", profile="prof-c", supervisor="desktop"),
                types.SimpleNamespace(kind="serve", profile="prof-d", supervisor="launchd"),
                types.SimpleNamespace(kind="other", profile="prof-e", supervisor="x"),
            ])
            cands, skipped = mod._gateway_recovery_partition(plan)
            reason_c = next((s["reason"] for s in skipped if s["profile"] == "prof-c"), "-")
            return "%s:%s:%s:%d" % (sorted(cands.items()), ",".join(s["profile"] for s in skipped), "desktop app owns" in reason_c, len(skipped))
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
