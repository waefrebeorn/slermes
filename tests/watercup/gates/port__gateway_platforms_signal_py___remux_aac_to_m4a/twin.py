'''twin for plugins/platforms/signal/adapter.py:_remux_aac_to_m4a.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "plugins/platforms/signal/adapter.py"
    PY_FN = "_remux_aac_to_m4a"
    C_FN = "sig_remux_aac_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("plugins.platforms.signal.adapter")
        import shutil as _sh
        _orig = getattr(_sh, "which", None)
        if _orig is not None:
            _sh.which = lambda _n, *_a, **_k: None
        try:
            r = mod._remux_aac_to_m4a(bytes.fromhex(fx.get("aac_hex") or ""))
            return "null" if r is None else "found"
        finally:
            if _orig is not None:
                _sh.which = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
