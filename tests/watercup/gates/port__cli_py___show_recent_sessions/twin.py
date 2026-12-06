"""twin for cli.py:_show_recent_sessions (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/cli_session_mixin.py"
    PY_FN = "_show_recent_sessions"
    C_FN = "_show_recent_sessions"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
