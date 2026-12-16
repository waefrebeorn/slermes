"""twin for agent/oneshot.py:run_oneshot (thin: shared runtime)."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/oneshot_port.py"
    PY_FN = "run_oneshot"
    C_FN = "agent_oneshot_run_oneshot"

    def norm(self, c, result):
        s = str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result))
        c.valstr(s + "\n")


_t = _Twin()
trace = _t.trace
run = _t.run
