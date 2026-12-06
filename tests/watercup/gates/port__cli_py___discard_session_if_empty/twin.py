"""twin for cli.py:_discard_session_if_empty (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/cli_session_mixin.py"
    PY_FN = "_discard_session_if_empty"
    C_FN = "_discard_session_if_empty"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
