"""twin for gateway/platforms/weixin.py:_send_message (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "sitecopy/grpc/_server.py"
    PY_FN = "_send_message"
    C_FN = "_send_message"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
