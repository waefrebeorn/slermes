"""twin for hermes_cli/debug.py:_sweep_expired_pastes (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/debug.py"
    PY_FN = "_sweep_expired_pastes"
    C_FN = "debug_sweep_expired_pastes"

    def call(self, inp, inputs, idx=0):
        # Temp HERMES_HOME with pastes/pending.json from the
        # fixture; delete_paste stubbed deterministically
        # (succeeds iff url contains "ok"), mirroring the
        # harness delete_cb. Real delete_paste does HTTP.
        import json as _json
        import os as _os
        import tempfile
        from pathlib import Path as _P
        fx = _json.loads(inp)
        home = _P(tempfile.mkdtemp(prefix="wc_pastes_"))
        pdir = home / "pastes"
        pdir.mkdir(parents=True, exist_ok=True)
        hx = fx.get("entries_hex")
        if hx:
            (pdir / "pending.json").write_bytes(bytes.fromhex(hx))
        old_home = _os.environ.get("HERMES_HOME")
        old_shome = _os.environ.get("SLERMES_HOME")
        _os.environ["HERMES_HOME"] = str(home)
        _os.environ.pop("SLERMES_HOME", None)
        mod = self._mod
        real_del = getattr(mod, "delete_paste", None)
        mod.delete_paste = lambda url: bool(url) and "ok" in url
        try:
            return self._fn(float(fx.get("now") or 0.0))
        finally:
            if real_del is not None:
                mod.delete_paste = real_del
            if old_home is None:
                _os.environ.pop("HERMES_HOME", None)
            else:
                _os.environ["HERMES_HOME"] = old_home
            if old_shome is not None:
                _os.environ["SLERMES_HOME"] = old_shome

    def norm(self, c, result):
        c.valstr("%d,%d" % (result[0], result[1]))


_t = _Twin()
trace = _t.trace
run = _t.run
