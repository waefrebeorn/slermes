"""twin for agent/credential_persistence.py:_fingerprint_value -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/credential_persistence.py"
    PY_FN = "_fingerprint_value"
    C_FN = "fingerprint_value"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
