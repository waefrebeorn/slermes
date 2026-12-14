"""twin for utils/files.py:normalize_proxy_env_vars -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "utils/files.py"
    PY_FN = "normalize_proxy_env_vars"
    C_FN = "util_normalize_proxy_env_vars"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
