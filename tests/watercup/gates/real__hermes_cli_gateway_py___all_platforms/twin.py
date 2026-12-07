"""twin for hermes_cli/gateway.py:_all_platforms."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/gateway.py"
    PY_FN = "_all_platforms"
    C_FN = "_all_platforms"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import hermes_cli.gateway_setup_wizard as _wiz
        cat_stub = types.ModuleType("hermes_cli.catalog_platform_listing")
        cat_stub.refresh_platform_plugins = lambda: None
        cat_stub.available_catalog_platforms = lambda provided: [types.SimpleNamespace(name=n, title=n.title()) for n in (fx.get("catalog_extra") or [])]
        reg_stub = types.ModuleType("gateway.platform_registry")
        reg_stub.platform_registry = types.SimpleNamespace(all_entries=lambda: [])
        saved_cat = sys.modules.get("hermes_cli.catalog_platform_listing")
        saved_reg = sys.modules.get("gateway.platform_registry")
        saved_plats = getattr(mod, "_PLATFORMS", None)
        try:
            sys.modules["hermes_cli.catalog_platform_listing"] = cat_stub
            sys.modules["gateway.platform_registry"] = reg_stub
            mod._PLATFORMS = [dict(p) for p in (fx.get("platforms") or [])]
            r = self._fn(catalog=bool(fx.get("catalog")))
            return ",".join(str(p.get("key")) for p in r)
        finally:
            if saved_cat is None:
                sys.modules.pop("hermes_cli.catalog_platform_listing", None)
            else:
                sys.modules["hermes_cli.catalog_platform_listing"] = saved_cat
            if saved_reg is None:
                sys.modules.pop("gateway.platform_registry", None)
            else:
                sys.modules["gateway.platform_registry"] = saved_reg
            if saved_plats is not None:
                mod._PLATFORMS = saved_plats

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
