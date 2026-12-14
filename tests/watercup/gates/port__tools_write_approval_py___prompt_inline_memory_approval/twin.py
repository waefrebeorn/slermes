"""twin for tools/write_approval.py:_prompt_inline_memory_approval (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "approval/write_approval.py"
    PY_FN = "_prompt_inline_memory_approval"
    C_FN = "cli_tools_write_approval__prompt_inline_memory_approval"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
