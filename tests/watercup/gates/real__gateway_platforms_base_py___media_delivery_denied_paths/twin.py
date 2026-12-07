"""twin for gateway/platforms/base.py:_media_delivery_denied_paths."""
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
    PY_FN = "_media_delivery_denied_paths"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        from pathlib import Path as _P
        homes = fx.get("homes") or []
        saved = (mod._MEDIA_DELIVERY_DENIED_PREFIXES, mod._MEDIA_DELIVERY_DENIED_HOME_SUBPATHS, mod._ROOT_CREDENTIAL_PATHS, mod._credential_home_roots, mod._kanban_board_db_paths)
        saved_real = getattr(mod, "get_real_home", None)
        saved_env = (os.environ.get("HOME"), os.environ.get("USERPROFILE"))
        try:
            mod._MEDIA_DELIVERY_DENIED_PREFIXES = [_P(p) for p in (fx.get("prefixes") or [])]
            mod._MEDIA_DELIVERY_DENIED_HOME_SUBPATHS = list(fx.get("home_subs") or [])
            mod._ROOT_CREDENTIAL_PATHS = list(fx.get("cred_rels") or [])
            mod._credential_home_roots = lambda: [_P(p) for p in (fx.get("cred_roots") or [])]
            mod._kanban_board_db_paths = lambda: [_P(p) for p in (fx.get("kanban_dbs") or [])]
            if saved_real is not None:
                mod.get_real_home = lambda: homes[2] if len(homes) > 2 else ""
            os.environ["HOME"] = homes[1] if len(homes) > 1 else ""
            os.environ["USERPROFILE"] = homes[0] if homes else ""
            r = self._fn()
            return ",".join(str(p).replace("\\", "/") for p in r)
        finally:
            (mod._MEDIA_DELIVERY_DENIED_PREFIXES, mod._MEDIA_DELIVERY_DENIED_HOME_SUBPATHS, mod._ROOT_CREDENTIAL_PATHS, mod._credential_home_roots, mod._kanban_board_db_paths) = saved
            if saved_real is not None:
                mod.get_real_home = saved_real
            for k, v in zip(("HOME", "USERPROFILE"), saved_env):
                if v is None:
                    os.environ.pop(k, None)
                else:
                    os.environ[k] = v


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
