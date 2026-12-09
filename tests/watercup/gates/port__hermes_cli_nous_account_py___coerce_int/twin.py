"""twin for hermes_cli/nous_account.py:_coerce_int (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/config_set_scalars.py"
    PY_FN = "_coerce_int"
    C_FN = "nac_coerce_int"

    def norm(self, c, result):
        c.valstr(str(int(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
