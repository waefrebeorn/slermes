"""twin for tools/browser_lightpanda.py:_write_record (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/boot_bootstrap.py"
    PY_FN = "_write_record"
    C_FN = "_write_record"

    def norm(self, c, result):
        c.valstr("void")


_t = _Twin()
trace = _t.trace
run = _t.run
