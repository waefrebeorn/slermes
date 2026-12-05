"""twin for hermes_cli/auth.py:_resolve_zai_base_url (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/auth_zai_kimi.py"
    PY_FN = "_resolve_zai_base_url"
    C_FN = "auth_u_resolve_zai_base_url"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
