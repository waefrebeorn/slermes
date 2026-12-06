"""twin for hermes_cli/web_server.py:_validate_messaging_env_value (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_routers/messaging.py"
    PY_FN = "_validate_messaging_env_value"
    C_FN = "_validate_messaging_env_value"

    def norm(self, c, result):
        c.valstr("true" if result else "false")


_t = _Twin()
trace = _t.trace
run = _t.run
