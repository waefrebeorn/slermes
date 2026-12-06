"""twin for hermes_cli/web_server.py:_build_oauth_catalog (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_routers/oauth.py"
    PY_FN = "_build_oauth_catalog"
    C_FN = "_build_oauth_catalog"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
