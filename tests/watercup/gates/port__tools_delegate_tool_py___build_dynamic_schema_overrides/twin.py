"""twin for tools/delegate_tool.py:_build_dynamic_schema_overrides (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/delegate_task_tool.py"
    PY_FN = "_build_dynamic_schema_overrides"
    C_FN = "tools_delegate_tool_u_build_dynamic_schema_overrides"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
