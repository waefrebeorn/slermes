"""twin for gateway/platforms/base.py:_cache_dir_container_mounts."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/platforms/base.py"
    PY_FN = "_cache_dir_container_mounts"
    C_FN = "gw_cache_mounts_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import tools.credential_files as _cf
        saved_active = mod._docker_env_active
        saved_get = _cf.get_cache_directory_mounts
        def _get():
            if fx.get("raises"):
                raise RuntimeError("boom")
            return fx.get("mounts") or []
        try:
            mod._docker_env_active = lambda: bool(fx.get("active"))
            _cf.get_cache_directory_mounts = _get
            r = self._fn()
            return ";".join("%s=%s" % (str(h).replace("\\", "/"), str(c).replace("\\", "/")) for h, c in r)
        finally:
            mod._docker_env_active = saved_active
            _cf.get_cache_directory_mounts = saved_get

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
