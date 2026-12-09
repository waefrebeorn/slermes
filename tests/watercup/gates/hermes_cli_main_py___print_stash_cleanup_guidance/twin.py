"""twin for hermes_cli/main.py:_print_stash_cleanup_guidance (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/update_cmd_stash.py"
    PY_FN = "_print_stash_cleanup_guidance"
    C_FN = "main_u_print_stash_cleanup_guidance"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
