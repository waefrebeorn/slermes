'''twin for hermes_cli/model_catalog.py:refresh_interval_seconds.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/model_catalog.py"
    PY_FN = "refresh_interval_seconds"
    C_FN = "mct33_refresh_interval_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.model_catalog")
        _orig = getattr(mod, "_load_catalog_config", None)
        if _orig is not None:
            mod._load_catalog_config = lambda: {"ttl_hours": fx.get("ttl_hours") or 0.0}
        try:
            return repr(mod.refresh_interval_seconds())
        finally:
            if _orig is not None:
                mod._load_catalog_config = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
