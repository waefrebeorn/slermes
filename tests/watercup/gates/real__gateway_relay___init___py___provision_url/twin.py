"""twin for gateway/relay/__init__.py:_provision_url."""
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
    PY_MODULE = "gateway/relay/__init__.py"
    PY_FN = "_provision_url"
    C_FN = "_provision_url"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            return self._mod._provision_url("wss://relay.example/relay")
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
