"""twin for tools/browser_tool.py:evaluate_url_safety (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/browser_url_policy.py"
    PY_FN = "evaluate_url_safety"
    C_FN = "evaluate_url_safety"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
