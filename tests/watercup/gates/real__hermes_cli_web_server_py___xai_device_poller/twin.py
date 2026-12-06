"""twin for hermes_cli/web_server.py:_xai_device_poller (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_server_oauth.py"
    PY_FN = "_xai_device_poller"
    C_FN = "_xai_device_poller"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
