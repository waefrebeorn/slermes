"""twin for hermes_cli/web_server.py:_channel_managed_env_keys (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_server_messaging.py"
    PY_FN = "_channel_managed_env_keys"
    C_FN = "_channel_managed_env_keys"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
