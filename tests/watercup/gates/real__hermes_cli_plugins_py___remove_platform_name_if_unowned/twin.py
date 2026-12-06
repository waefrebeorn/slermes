"""twin for hermes_cli/plugins.py:_remove_platform_name_if_unowned (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/plugins_ledger.py"
    PY_FN = "_remove_platform_name_if_unowned"
    C_FN = "_remove_platform_name_if_unowned"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
