"""twin for hermes_cli/auth.py:_adopt_oauth_material (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/auth_oauth_grants.py"
    PY_FN = "_adopt_oauth_material"
    C_FN = "_adopt_oauth_material"

    def norm(self, c, result):
        c.valstr("void")


_t = _Twin()
trace = _t.trace
run = _t.run
