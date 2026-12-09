"""twin for hermes_cli/update_cmd_fleet.py:_service_unit_supports_graceful_sigusr1_restart."""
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
    PY_FN = "_service_unit_supports_graceful_sigusr1_restart"
    C_FN = "_service_unit_supports_graceful_sigusr1_restart"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            # Strengthened: the generated twin rendered four fixed
            # unit names for every input. Pass the fixture unit.
            f = self._mod._service_unit_supports_graceful_sigusr1_restart
            return str(f(fx.get("unit")))
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
