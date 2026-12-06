"""twin for cli.py:_normalize_model_for_provider (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/cli_model_switch_mixin.py"
    PY_FN = "_normalize_model_for_provider"
    C_FN = "hcli_normalize_model_for_provider"

    def norm(self, c, result):
        c.valstr("true" if result else "false")


_t = _Twin()
trace = _t.trace
run = _t.run
