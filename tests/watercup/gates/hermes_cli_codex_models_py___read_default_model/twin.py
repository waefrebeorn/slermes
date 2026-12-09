'''twin for hermes_cli/codex_models.py:_read_default_model.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/codex_models.py"
    PY_FN = "_read_default_model"
    C_FN = "cm_read_default_model"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.codex_models")
        from pathlib import Path as _P
        import tempfile as _tf
        home = _P(_tf.mkdtemp(prefix="wc_cmdefault_"))
        if fx.get("exists", True):
            (home / "config.toml").write_bytes(bytes.fromhex(fx.get("text_hex") or ""))
        r = mod._read_default_model(home)
        return "null" if r is None else r

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
