"""twin for cli.py:_normalize_git_bash_path (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/worktree_ops.py"
    PY_FN = "_normalize_git_bash_path"
    C_FN = "cli_normalize_git_bash_path"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else ("" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
