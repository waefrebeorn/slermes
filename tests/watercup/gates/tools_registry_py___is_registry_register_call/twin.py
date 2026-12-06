"""twin for tools/registry.py:_is_registry_register_call (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "scripts/check_tool_discovery.py"
    PY_FN = "_is_registry_register_call"
    C_FN = "tools_registry_u_is_registry_register_call"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
