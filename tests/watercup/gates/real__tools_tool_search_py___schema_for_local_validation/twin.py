"""twin for tools/tool_search.py:_schema_for_local_validation (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/tool_search_validation.py"
    PY_FN = "_schema_for_local_validation"
    C_FN = "_schema_for_local_validation"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else ("" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
