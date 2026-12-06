"""twin for cli.py:_worktree_branch_pushed_exact (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/worktree_ops.py"
    PY_FN = "_worktree_branch_pushed_exact"
    C_FN = "_worktree_branch_pushed_exact"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
