"""twin for gateway/run.py:_get_proxy_url (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "gateway/run_turn.py"
    PY_FN = "_get_proxy_url"
    C_FN = "_get_proxy_url"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
