"""twin for agent/oneshot.py:render_template (thin: shared runtime)."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/oneshot_port.py"
    PY_FN = "render_template"
    C_FN = "agent_oneshot_render_template"

    def norm(self, c, result):
        s = str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result))
        c.valstr(s + "\n")


_t = _Twin()
trace = _t.trace
run = _t.run
