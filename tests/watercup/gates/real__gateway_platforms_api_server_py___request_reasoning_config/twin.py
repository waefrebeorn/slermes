"""twin for gateway/platforms/api_server.py:_request_reasoning_config (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "gateway/platforms/api_server_request_options.py"
    PY_FN = "_request_reasoning_config"
    C_FN = "_request_reasoning_config"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
