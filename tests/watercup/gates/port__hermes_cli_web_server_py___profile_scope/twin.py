"""twin for hermes_cli/web_server.py:_profile_scope (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_server_profiles.py"
    PY_FN = "_profile_scope"
    C_FN = "_profile_scope"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
