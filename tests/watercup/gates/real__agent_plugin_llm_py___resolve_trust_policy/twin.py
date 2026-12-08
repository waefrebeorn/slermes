"""twin for agent/plugin_llm.py:_resolve_trust_policy."""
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
    PY_FN = "_resolve_trust_policy"
    C_FN = "_resolve_trust_policy"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            import importlib as _il
            mod = self._mod
            cfgmod = _il.import_module("hermes_cli.config")
            orig = cfgmod.load_config_readonly
            try:
                cfgmod.load_config_readonly = lambda: {"plugins": {"entries": {"p1": {"llm": {"allow_model_override": True, "allowed_models": ["GPT-X", "*"], "allowed_providers": ["OpenAI"]}}}}}
                pol = mod._resolve_trust_policy("p1")
                empty = mod._resolve_trust_policy("")
                cfgmod.load_config_readonly = lambda: {}
                missing = mod._resolve_trust_policy("p1")
                return "%s:%s:%s:%s:%s:%s" % (pol.allow_model_override, pol.allow_any_model, sorted(pol.allowed_providers) if pol.allowed_providers is not None else None, pol.allow_provider_override, empty.plugin_id == "", missing.allowed_providers)
            finally:
                cfgmod.load_config_readonly = orig
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
