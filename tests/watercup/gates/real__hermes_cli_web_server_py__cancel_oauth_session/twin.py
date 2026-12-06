"""twin for hermes_cli/web_server.py:cancel_oauth_session (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_routers/oauth.py"
    PY_FN = "cancel_oauth_session"
    C_FN = "cancel_oauth_session"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
