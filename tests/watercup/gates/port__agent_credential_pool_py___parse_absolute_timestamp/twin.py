"""twin for agent/credential_pool.py:_parse_absolute_timestamp (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "agent/credential_pool_timestamps.py"
    PY_FN = "_parse_absolute_timestamp"
    C_FN = "cpl_parse_absolute_timestamp"

    def norm(self, c, result):
        c.valstr("%.17g" % float(result))


_t = _Twin()
trace = _t.trace
run = _t.run
