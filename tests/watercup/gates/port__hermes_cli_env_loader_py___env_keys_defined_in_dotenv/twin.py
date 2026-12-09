"""twin for hermes_cli/env_loader.py:_env_keys_defined_in_dotenv (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/env_loader.py"
    PY_FN = "_env_keys_defined_in_dotenv"
    C_FN = "hermes_cli_env_loader_env_keys"

    def call(self, inp, inputs, idx=0):
        # Materialize fixture env_hex as a temp file (or leave
        # absent), mirroring the harness. Rendered sorted-join
        # in norm (Python sets have no order).
        import json as _json
        import tempfile
        from pathlib import Path as _P
        fx = _json.loads(inp)
        d = _P(tempfile.mkdtemp(prefix="wc_envkeys_"))
        p = d / "test.env"
        hx = fx.get("env_hex")
        if hx:
            p.write_bytes(bytes.fromhex(hx))
        return self._fn(p)

    def norm(self, c, result):
        c.valstr(",".join(sorted(result)) if result else "")


_t = _Twin()
trace = _t.trace
run = _t.run
