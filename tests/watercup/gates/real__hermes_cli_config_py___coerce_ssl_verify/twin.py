"""twin for hermes_cli/config.py:_coerce_ssl_verify (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/config_providers.py"
    PY_FN = "_coerce_ssl_verify"
    C_FN = "config_coerce_ssl_verify"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
