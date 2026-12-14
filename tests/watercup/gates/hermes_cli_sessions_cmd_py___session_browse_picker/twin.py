"""twin for hermes_cli/sessions_cmd.py:_session_browse_picker (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/sessions_cmd_browse.py"
    PY_FN = "_session_browse_picker"
    C_FN = "main_u_session_browse_picker"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
