'''twin for hermes_cli/install_identity.py:get_install_id.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/install_identity.py"
    PY_FN = "get_install_id"
    C_FN = "ii29_get_install_id_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(bytes.fromhex(_json.loads(inp)["fx_hex"]).decode("utf-8")) if "fx_hex" in inp else _json.loads(inp)
        from pathlib import Path as _P
        mod = _sys.modules.get("hermes_cli.install_identity")
        _cache = {}
        if fx.get("cache_value") is not None:
            _cache["value"] = fx.get("cache_value")
        if fx.get("cache_root") is not None:
            _cache["root"] = fx.get("cache_root")
        _orig_root = getattr(mod, "get_default_hermes_root", None)
        _orig_create = getattr(mod, "read_or_create_install_id", None)
        if _orig_root is not None:
            mod.get_default_hermes_root = lambda: _P(fx.get("root") or "")
        if _orig_create is not None:
            mod.read_or_create_install_id = lambda root: fx.get("created")
        try:
            r = mod.get_install_id(cache=_cache)
            return "null" if r is None else r
        finally:
            if _orig_root is not None:
                mod.get_default_hermes_root = _orig_root
            if _orig_create is not None:
                mod.read_or_create_install_id = _orig_create

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
