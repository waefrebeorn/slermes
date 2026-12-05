"""twin for hermes_cli/update_cmd.py:_discard_staged (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/update_cmd_zip.py"
    PY_FN = "_discard_staged"
    C_FN = "uc_discard_staged"

    def norm(self, c, result):
        c.valstr("void")


_t = _Twin()
trace = _t.trace
run = _t.run
