"""twin for tools/skills_hub.py:_fetch_file_bytes (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/skills_hub_github.py"
    PY_FN = "_fetch_file_bytes"
    C_FN = "tools_skills_hub_u_fetch_file_bytes"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
