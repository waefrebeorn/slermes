"""twin for hermes_cli/plugins_cmd.py:_stash_ref (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/plugins_cmd_git.py"
    PY_FN = "_stash_ref"
    C_FN = "_stash_ref"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
