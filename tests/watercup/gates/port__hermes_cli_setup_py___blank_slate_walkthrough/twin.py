"""twin for hermes_cli/setup.py:_blank_slate_walkthrough (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/setup_quick.py"
    PY_FN = "_blank_slate_walkthrough"
    C_FN = "_blank_slate_walkthrough"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
