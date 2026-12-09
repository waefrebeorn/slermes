"""twin for gateway/platforms/yuanbao.py:set_active (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/cli_modern_layout.py"
    PY_FN = "set_active"
    C_FN = "yb_set_active"

    def norm(self, c, result):
        c.valstr("void")


_t = _Twin()
trace = _t.trace
run = _t.run
