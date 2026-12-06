"""twin for tools/subagent_worktree.py:resolve_repo_root (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "agent/subagents/worktree.py"
    PY_FN = "resolve_repo_root"
    C_FN = "resolve_repo_root"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
