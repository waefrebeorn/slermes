"""twin for hermes_cli/profiles.py:import_profile."""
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
    PY_FN = "import_profile"
    C_FN = "profile_import_profile"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            import tarfile as _tarfile
            import shutil
            import contextlib as _ctxmod
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-impp-"))
            arc = d / "p.tar.gz"
            data = b"model:\n  default: x\n"
            with _tarfile.open(arc, "w:gz") as tf:
                info = _tarfile.TarInfo("agentx/config.yaml")
                info.size = len(data)
                tf.addfile(info, io.BytesIO(data))
            target_root = d / "profiles"
            saved = {k: sys.modules.get(k) for k in ("hermes_cli.profile_provision", "hermes_cli.profiles_initialization")}
            orig_gpd = mod.get_profile_dir
            try:
                mod.get_profile_dir = lambda canon: target_root / canon
                prov = types.ModuleType("hermes_cli.profile_provision")
                prov._create_lock = lambda canon: _ctxmod.nullcontext()
                initmod = types.ModuleType("hermes_cli.profiles_initialization")
                initmod.prepare_imported_tree = lambda p: None
                def _pub(extracted, profile_dir, err):
                    Path(profile_dir).parent.mkdir(parents=True, exist_ok=True)
                    shutil.move(str(extracted), str(profile_dir))
                initmod.publish_staging = _pub
                sys.modules["hermes_cli.profile_provision"] = prov
                sys.modules["hermes_cli.profiles_initialization"] = initmod
                result = mod.import_profile(str(arc))
                return "%s:%s" % (result == target_root / "agentx", (result / "config.yaml").exists())
            finally:
                mod.get_profile_dir = orig_gpd
                for _k, _v in saved.items():
                    if _v is None:
                        sys.modules.pop(_k, None)
                    else:
                        sys.modules[_k] = _v
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
