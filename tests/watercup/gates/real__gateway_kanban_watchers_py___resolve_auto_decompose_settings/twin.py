"""twin for gateway/kanban_watchers.py:_resolve_auto_decompose_settings (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "gateway/kanban_watchers_common.py"
    PY_FN = "_resolve_auto_decompose_settings"
    C_FN = "gateway_kanban_watchers_u_resolve_auto_decompose_settings"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
