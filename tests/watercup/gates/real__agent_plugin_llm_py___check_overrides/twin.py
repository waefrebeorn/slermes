"""twin for agent/plugin_llm.py:_check_overrides."""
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
import types
from datetime import datetime, timedelta, timezone, UTC
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/plugin_llm.py"
    PY_FN = "_check_overrides"
    C_FN = "_check_overrides"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            TP = vars(mod).get("_TrustPolicy")
            pol = TP(plugin_id="p1", allow_provider_override=True, allowed_providers=frozenset({"openai"}), allow_model_override=True, allow_any_model=True)
            a = mod._check_overrides(pol, requested_provider=" OpenAI ", requested_model="anything", requested_agent_id=None, requested_profile=None)
            err = "none"
            try:
                mod._check_overrides(pol, requested_provider="evil", requested_model=None, requested_agent_id=None, requested_profile=None)
            except Exception as exc:
                err = type(exc).__name__
            pol2 = TP(plugin_id="p1", allow_agent_id_override=True)
            b = mod._check_overrides(pol2, requested_provider=None, requested_model=None, requested_agent_id=" agent-9 ", requested_profile=None)
            return "%s:%s:%s:%d:%s:%s" % (a[0], a[1], a[2], len(b[2]), err, b[3])
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
