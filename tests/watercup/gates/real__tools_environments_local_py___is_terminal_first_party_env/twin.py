"""twin for tools/environments/local.py:_is_terminal_first_party_env (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/environments/local_env_policy.py"
    PY_FN = "_is_terminal_first_party_env"
    C_FN = "_is_terminal_first_party_env"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
