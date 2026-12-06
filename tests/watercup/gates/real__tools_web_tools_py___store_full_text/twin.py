"""twin for tools/web_tools.py:_store_full_text (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/web_tools_truncate.py"
    PY_FN = "_store_full_text"
    C_FN = "_store_full_text"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
