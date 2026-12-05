"""twin for hermes_cli/auth.py:strip_cloned_single_use_oauth_grants (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/auth_oauth_grants.py"
    PY_FN = "strip_cloned_single_use_oauth_grants"
    C_FN = "strip_cloned_single_use_oauth_grants"

    def norm(self, c, result):
        c.valstr("void")


_t = _Twin()
trace = _t.trace
run = _t.run
