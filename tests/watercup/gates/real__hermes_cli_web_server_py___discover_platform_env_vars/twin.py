"""twin for hermes_cli/web_server.py:_discover_platform_env_vars (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_server_messaging.py"
    PY_FN = "_discover_platform_env_vars"
    C_FN = "_discover_platform_env_vars"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
