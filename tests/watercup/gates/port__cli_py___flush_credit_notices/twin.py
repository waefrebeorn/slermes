"""twin for cli.py:_flush_credit_notices (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/cli_stream_mixin.py"
    PY_FN = "_flush_credit_notices"
    C_FN = "hcli_flush_credit_notices"

    def norm(self, c, result):
        c.valstr("void")


_t = _Twin()
trace = _t.trace
run = _t.run
