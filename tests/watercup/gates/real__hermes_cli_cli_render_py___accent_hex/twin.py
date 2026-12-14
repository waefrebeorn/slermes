"""twin for hermes_cli/cli_render.py:_accent_hex (thin: shared runtime)."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/cli_render.py"
    PY_FN = "_accent_hex"
    C_FN = "cl2_accent_hex"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
