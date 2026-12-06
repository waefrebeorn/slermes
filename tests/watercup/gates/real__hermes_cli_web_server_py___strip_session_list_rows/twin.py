"""twin for hermes_cli/web_server.py:_strip_session_list_rows (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_server_gateway.py"
    PY_FN = "_strip_session_list_rows"
    C_FN = "_strip_session_list_rows"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
