'''twin for hermes_cli/codex_models.py:_read_cache_models.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/codex_models.py"
    PY_FN = "_read_cache_models"
    C_FN = "cm_read_cache_models"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.codex_models")
        from pathlib import Path as _P
        import tempfile as _tf
        home = _P(_tf.mkdtemp(prefix="wc_cmcache_"))
        if fx.get("exists", True):
            (home / "models_cache.json").write_bytes(bytes.fromhex(fx.get("text_hex") or ""))
        return ",".join(mod._read_cache_models(home))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
