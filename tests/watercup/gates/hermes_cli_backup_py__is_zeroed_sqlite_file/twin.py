'''twin for sqlite_support.py:is_zeroed_sqlite_file (temp file materialized).'''
from pathlib import Path as _P

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "sqlite_support.py"
    PY_FN = "is_zeroed_sqlite_file"
    C_FN = "bk_is_zeroed_sqlite_file"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import tempfile as _tf
        fx = _json.loads(inp)
        mod = _sys.modules.get("sqlite_support")
        root = _P(_tf.mkdtemp(prefix="wc_zeroed_"))
        p = root / "state.db"
        if fx.get("exists", True):
            p.write_bytes(bytes.fromhex(fx.get("content_hex") or ""))
        kw = {}
        if fx.get("probe_bytes") is not None:
            kw["probe_bytes"] = fx["probe_bytes"]
        return "true" if mod.is_zeroed_sqlite_file(p, **kw) else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
