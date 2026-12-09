"""twin for hermes_cli/cli_render.py:_accent_hex."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/cli_render.py"
    PY_FN = "_accent_hex"
    C_FN = "cl2_accent_hex"

    def call(self, inp, inputs, idx=0):
        import sys as _sys
        mod = _sys.modules.get("hermes_cli.cli_render")
        return mod._accent_hex()

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
