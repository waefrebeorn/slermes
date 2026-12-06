"""twin for cli.py:_fmt_stash_age (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/cli_status_bar_mixin.py"
    PY_FN = "_fmt_stash_age"
    C_FN = "_fmt_stash_age"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
