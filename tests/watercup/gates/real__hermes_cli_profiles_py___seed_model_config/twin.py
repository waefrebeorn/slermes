"""twin for hermes_cli/profiles.py:_seed_model_config."""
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
    PY_FN = "_seed_model_config"
    C_FN = "_seed_model_config"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            import hermes_constants as _hc
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-seed-"))
            src_home = d / "srchome"
            src_home.mkdir(parents=True)
            (src_home / "config.yaml").write_text("model:\n  default: seed-model\n  provider: seed-prov\n", encoding="utf-8")
            prof = d / "prof"
            prof.mkdir(parents=True)
            orig_home = _hc.get_hermes_home
            try:
                _hc.get_hermes_home = lambda: src_home
                mod._seed_model_config(prof)
                data = mod._load_yaml_dict(prof / "config.yaml") or {}
                model = data.get("model") if isinstance(data.get("model"), dict) else {}
                return "%s:%s:%s" % ((prof / "config.yaml").exists(), model.get("default"), model.get("provider"))
            finally:
                _hc.get_hermes_home = orig_home
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
