'''twin for hermes_cli/dump.py:_dotenv_key_names (temp .env).'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/dump.py"
    PY_FN = "_dotenv_key_names"
    C_FN = "dp_dotenv_key_names_file"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import tempfile as _tf
        from pathlib import Path as _P
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.dump")
        root = _P(_tf.mkdtemp(prefix="wc_dotenv_"))
        envp = root / ".env"
        if fx.get("exists", True):
            envp.write_bytes(bytes.fromhex(fx.get("content_hex") or ""))
        orig = getattr(mod, "get_env_path", None)
        if orig is not None:
            mod.get_env_path = lambda: envp
        try:
            return ",".join(sorted(mod._dotenv_key_names()))
        finally:
            if orig is not None:
                mod.get_env_path = orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
