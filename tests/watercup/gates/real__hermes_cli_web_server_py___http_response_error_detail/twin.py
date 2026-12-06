"""twin for hermes_cli/web_server.py:_http_response_error_detail (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_routers/oauth.py"
    PY_FN = "_http_response_error_detail"
    C_FN = "_http_response_error_detail"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
