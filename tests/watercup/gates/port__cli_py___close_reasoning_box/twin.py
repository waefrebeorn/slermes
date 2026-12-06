"""twin for cli.py:_close_reasoning_box (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/cli_stream_mixin.py"
    PY_FN = "_close_reasoning_box"
    C_FN = "hcli_close_reasoning_box"

    def norm(self, c, result):
        c.valstr("void")


_t = _Twin()
trace = _t.trace
run = _t.run
