"""twin for gateway/run.py:_consume_pending_native_image_paths (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "gateway/run_inbound.py"
    PY_FN = "_consume_pending_native_image_paths"
    C_FN = "_consume_pending_native_image_paths"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
