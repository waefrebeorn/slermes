"""twin for gateway/platforms/yuanbao.py:_authenticate (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "sitecopy/aiohttp/client_middleware_digest_auth.py"
    PY_FN = "_authenticate"
    C_FN = "_authenticate"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
