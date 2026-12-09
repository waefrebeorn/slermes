'''twin for gateway/pairing.py:_default_pairing_dir.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/pairing.py"
    PY_FN = "_default_pairing_dir"
    C_FN = "gpr_default_pairing_dir_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("gateway.pairing")
        import hermes_constants as _hc
        from pathlib import Path as _P
        _orig_pd = getattr(mod, "PAIRING_DIR", None)
        _orig_home = getattr(_hc, "get_hermes_home", None)
        _pd = fx.get("pairing_dir")
        mod.PAIRING_DIR = _P(_pd) if _pd else None
        if _orig_home is not None:
            _hc.get_hermes_home = lambda: _P(fx.get("home") or "")
        _legacy = _P(fx.get("home") or "") / "pairing"
        if fx.get("legacy_full"):
            _legacy.mkdir(parents=True, exist_ok=True)
            (_legacy / "x.txt").write_text("x")
        else:
            import shutil as _sh
            _sh.rmtree(_legacy, ignore_errors=True)
        try:
            return str(mod._default_pairing_dir()).replace(chr(92), "/")
        finally:
            mod.PAIRING_DIR = _orig_pd
            if _orig_home is not None:
                _hc.get_hermes_home = _orig_home

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
