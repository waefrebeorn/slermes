"""twin for gateway/platforms/api_server.py:_write_sse_responses (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "gateway/platforms/api_server_openai_routes.py"
    PY_FN = "_write_sse_responses"
    C_FN = "_write_sse_responses"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
