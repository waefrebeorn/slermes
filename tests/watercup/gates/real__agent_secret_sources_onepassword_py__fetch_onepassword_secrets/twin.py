"""twin for agent/secret_sources/onepassword.py:fetch_onepassword_secrets -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/secret_sources/onepassword.py"
    PY_FN = "fetch_onepassword_secrets"
    C_FN = "opw_fetch_onepassword_secrets"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
