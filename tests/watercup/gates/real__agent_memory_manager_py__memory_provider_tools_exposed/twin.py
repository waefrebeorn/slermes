"""twin for agent/memory_manager.py:memory_provider_tools_exposed (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "agent/memory_manager_tools.py"
    PY_FN = "memory_provider_tools_exposed"
    C_FN = "memory_provider_tools_exposed"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
